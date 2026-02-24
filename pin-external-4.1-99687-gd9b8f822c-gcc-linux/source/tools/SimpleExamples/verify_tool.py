import subprocess
import os
import sys

def run_command(cmd, cwd="."):
    print(f"Running: {cmd}")
    result = subprocess.run(cmd, shell=True, capture_output=True, text=True, cwd=cwd)
    return result

def verify():
    tool_so = "obj-intel64/comp_tool.so"
    test_app = "./test_suite"
    output_file = "comp_tool.out"

    # 1. Compile test suite
    res = run_command("g++ -g -fno-builtin -o test_suite test_suite.cpp")
    if res.returncode != 0:
        print("FAIL: Compilation of test_suite.cpp failed")
        print(res.stderr)
        return False

    # 2. Run Pin tool
    res = run_command(f"../../../pin -t {tool_so} -- {test_app}")
    if res.returncode != 0:
        print("FAIL: Pin execution failed")
        print(res.stderr)
        return False

    # 3. Check output file
    if not os.path.exists(output_file):
        print(f"FAIL: {output_file} was not created")
        return False

    with open(output_file, "r") as f:
        content = f.read()

    # 4. Verify requirements
    checks = {
        "Instruction Analysis": "---------- Instruction Analysis ----------" in content,
        "Memory Analysis": "---------- Memory Analysis ----------" in content,
        "Function Call Analysis": "---------- Function Call Analysis ----------" in content,
        "Top 10 Opcodes": "---------- Top 10 Frequent Instructions ----------" in content,
        "Alert: strcpy": "[Alert]" in content and "strcpy" in content,
        "Alert: strcat": "[Alert]" in content and "strcat" in content,
        "Alert: sprintf": "[Alert]" in content and "sprintf" in content,
        "Instruction Counts": "Total Instructions:" in content and "Branch Instructions:" in content,
        "Memory Counts": "Total Memory Reads:" in content and "Total Bytes Read:" in content
    }

    all_pass = True
    print("\n--- Verification Results ---")
    for check, passed in checks.items():
        status = "PASS" if passed else "FAIL"
        print(f"[{status}] {check}")
        if not passed:
            all_pass = False

    return all_pass

if __name__ == "__main__":
    if verify():
        print("\nOVERALL STATUS: SUCCESS")
        sys.exit(0)
    else:
        print("\nOVERALL STATUS: FAILURE")
        sys.exit(1)
