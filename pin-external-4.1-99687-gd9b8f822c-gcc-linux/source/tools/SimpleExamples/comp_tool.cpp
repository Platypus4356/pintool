#include "pin.H"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <unistd.h>

/* ===================================================================== */
/* Global Variables */
/* ===================================================================== */

UINT64 total_ins = 0;
UINT64 branch_ins = 0;
UINT64 call_ins = 0;
UINT64 ret_ins = 0;

UINT64 memory_reads = 0;
UINT64 memory_writes = 0;
UINT64 bytes_read = 0;
UINT64 bytes_written = 0;

std::map<ADDRINT, UINT64> function_calls;
std::map<ADDRINT, std::string> routine_names;
std::map<UINT32, UINT64> opcode_counts;

struct SecurityAlert {
    std::string func_name;
    std::string filename;
    INT32 line;
    ADDRINT return_ip;
};
std::vector<SecurityAlert> security_alerts;

std::ofstream OutFile;

/* ===================================================================== */
/* Commandline Switches */
/* ===================================================================== */

KNOB<std::string> KnobOutputFile(KNOB_MODE_WRITEONCE, "pintool", "o", "comp_tool.out", "specify output file name");

/* ===================================================================== */
/* Analysis Routines */
/* ===================================================================== */

VOID docount() { total_ins++; }
VOID dobranch() { branch_ins++; }
VOID docall() { call_ins++; }
VOID doret() { ret_ins++; }

VOID docount_opcode(UINT32 opcode) { opcode_counts[opcode]++; }

VOID RecordMemRead(UINT32 size) {
    memory_reads++;
    bytes_read += size;
}

VOID RecordMemWrite(UINT32 size) {
    memory_writes++;
    bytes_written += size;
}

VOID RecordFunctionCall(ADDRINT addr) {
    function_calls[addr]++;
}

// Buffered alert saving. We resolve symbols here because they may be unavailable in Fini.
VOID UnsafeCall(const CHAR *name, ADDRINT returnIp) {
    INT32 line = 0;
    std::string filename = "";
    
    // Acquire client lock for symbol resolution during analysis
    PIN_LockClient();
    PIN_GetSourceLocation(returnIp - 1, NULL, &line, &filename);
    PIN_UnlockClient();

    security_alerts.push_back({name, filename, line, returnIp});
}

bool isUnsafeMatch(const std::string& name, const std::string& unsafe) {
    if (name == unsafe) return true;
    if (name == unsafe + "@plt") return true;
    if (name == "__" + unsafe) return true;
    if (name == "_IO_" + unsafe) return true;
    if (name == "__GI_" + unsafe) return true;
    if (name == "__GI___" + unsafe) return true;
    // Catch internal versions like __strcpy_sse2 or __strcpy_avx2
    if (name.find("__" + unsafe + "_") == 0) return true;
    return false;
}

/* ===================================================================== */
/* Instrumentation Routines */
/* ===================================================================== */

VOID Instruction(INS ins, VOID *v) {
    // Total instruction count
    INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)docount, IARG_END);

    // Branch, Call, Ret breakdown
    if (INS_IsBranch(ins)) {
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)dobranch, IARG_END);
    }
    if (INS_IsCall(ins)) {
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)docall, IARG_END);
    }
    if (INS_IsRet(ins)) {
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)doret, IARG_END);
    }

    // Top 10 opcodes
    INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)docount_opcode, IARG_UINT32, INS_Opcode(ins), IARG_END);

    // Memory monitoring
    UINT32 memOperands = INS_MemoryOperandCount(ins);
    for (UINT32 memOp = 0; memOp < memOperands; memOp++) {
        if (INS_MemoryOperandIsRead(ins, memOp)) {
            INS_InsertPredicatedCall(ins, IPOINT_BEFORE, (AFUNPTR)RecordMemRead, IARG_UINT32, INS_MemoryOperandSize(ins, memOp), IARG_END);
        }
        if (INS_MemoryOperandIsWritten(ins, memOp)) {
            INS_InsertPredicatedCall(ins, IPOINT_BEFORE, (AFUNPTR)RecordMemWrite, IARG_UINT32, INS_MemoryOperandSize(ins, memOp), IARG_END);
        }
    }
}

VOID Routine(RTN rtn, VOID *v) {
    RTN_Open(rtn);
    ADDRINT addr = RTN_Address(rtn);
    std::string name = RTN_Name(rtn);
    routine_names[addr] = name;
    
    // Function call counting
    RTN_InsertCall(rtn, IPOINT_BEFORE, (AFUNPTR)RecordFunctionCall, IARG_ADDRINT, addr, IARG_END);

    // Unsafe string function detection
    const CHAR *unsafe_funcs[] = {"strcpy", "strncpy", "strcat", "strncat", "gets", "sprintf", "vsprintf"};
    for (const CHAR *u : unsafe_funcs) {
        if (isUnsafeMatch(name, u)) {
            // Use returnIp to find the caller, but subtract 1 to get inside the call instruction
            RTN_InsertCall(rtn, IPOINT_BEFORE, (AFUNPTR)UnsafeCall, IARG_PTR, u, IARG_RETURN_IP, IARG_END);
            break;
        }
    }

    RTN_Close(rtn);
}

/* ===================================================================== */

VOID Fini(INT32 code, VOID *v) {
    if (!security_alerts.empty()) {
        for (const auto& alert : security_alerts) {
            if (!alert.filename.empty()) {
                std::string rel_path = alert.filename;
                char cwd[1024];
                if (getcwd(cwd, sizeof(cwd)) != NULL) {
                    std::string current_dir(cwd);
                    if (alert.filename.find(current_dir) == 0) {
                        rel_path = alert.filename.substr(current_dir.length());
                        if (!rel_path.empty() && rel_path[0] == '/') {
                            rel_path = rel_path.substr(1);
                        }
                    }
                }
                OutFile << "[Alert] " << alert.line << " " << rel_path << " Call to unsafe string function: " << alert.func_name << std::endl;
            } else {
                OutFile << "[Alert] Unknown Unknown Call to unsafe string function: " << alert.func_name << std::endl;
            }
        }
    }

    OutFile << "---------- Instruction Analysis ----------" << std::endl;
    OutFile << "Total Instructions: " << total_ins << std::endl;
    OutFile << "Branch Instructions: " << branch_ins << std::endl;
    OutFile << "Call Instructions: " << call_ins << std::endl;
    OutFile << "Return Instructions: " << ret_ins << std::endl;
    OutFile << std::endl;

    OutFile << "---------- Memory Analysis ----------" << std::endl;
    OutFile << "Total Memory Reads: " << memory_reads << std::endl;
    OutFile << "Total Memory Writes: " << memory_writes << std::endl;
    OutFile << "Total Bytes Read: " << bytes_read << std::endl;
    OutFile << "Total Bytes Written: " << bytes_written << std::endl;
    OutFile << std::endl;

    OutFile << "---------- Function Call Analysis ----------" << std::endl;
    std::vector<std::pair<ADDRINT, UINT64>> sorted_funcs(function_calls.begin(), function_calls.end());
    std::sort(sorted_funcs.begin(), sorted_funcs.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    for (auto const& [addr, count] : sorted_funcs) {
        std::string name = routine_names[addr];
        if (name.empty()) name = RTN_FindNameByAddress(addr);
        OutFile << "Routine: " << std::setw(25) << name << " Address: 0x" << std::hex << addr << std::dec << " Count: " << count << std::endl;
    }
    OutFile << std::endl;

    OutFile << "---------- Top 10 Frequent Instructions ----------" << std::endl;
    std::vector<std::pair<UINT32, UINT64>> sorted_opcodes(opcode_counts.begin(), opcode_counts.end());
    std::sort(sorted_opcodes.begin(), sorted_opcodes.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    int count = 0;
    for (auto const& [opcode, frequency] : sorted_opcodes) {
        if (count >= 10) break;
        OutFile << "Opcode: " << std::setw(15) << OPCODE_StringShort(opcode) << " Count: " << frequency << std::endl;
        count++;
    }
    OutFile << std::endl;

    OutFile.close();
}

/* ===================================================================== */
/* Main                                                                  */
/* ===================================================================== */

int main(int argc, char *argv[]) {
    PIN_InitSymbols();

    if (PIN_Init(argc, argv)) {
        return -1;
    }

    OutFile.open(KnobOutputFile.Value().c_str());

    INS_AddInstrumentFunction(Instruction, 0);
    RTN_AddInstrumentFunction(Routine, 0);
    PIN_AddFiniFunction(Fini, 0);

    PIN_StartProgram();

    return 0;
}
