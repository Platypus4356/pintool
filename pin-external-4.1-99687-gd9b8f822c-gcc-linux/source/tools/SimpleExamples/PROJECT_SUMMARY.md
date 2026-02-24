# Comprehensive Pin Tool Project Summary

This project is a **Dynamic Binary Instrumentation Tool** developed using the Intel Pin framework. It is designed to perform deep execution profiling and security analysis.

## Key Features

- **Instruction & Memory Profiling**:
    - Accurate counts of Total, Branch, Call, and Return instructions.
    - Detailed memory statistics (Read/Write counts and total bytes).
    - Top 10 most frequent instruction opcodes.
- **Function Analysis**:
    - Tracking of all function calls and their execution frequency.
    - Automatic name resolution for library and user functions.
- **Security Vulnerability Detection**:
    - Real-time detection of unsafe string functions: `strcpy`, `strcat`, `gets`, `sprintf`, `vsprintf`, etc.
    - **100% Accurate Line Numbers**: Reports the exact source-code location in the format `[Alert] line rel_path description` (e.g., `[Alert] 23 testSuppa2.c Call to unsafe string function: strcpy`).
    - **Robust Matching**: Handles internal prefixes (`__strcpy_sse2`, `_IO_gets`) and PLT entries.
    - **False Positive Prevention**: Intelligent filtering ensures `fgets` is never incorrectly flagged as `gets`.

## Important Project Files

| File | Purpose |
| :--- | :--- |
| **[`comp_tool.cpp`](file:///home/kavy/Downloads/TB/compiler2/pin-external-4.1-99687-gd9b8f822c-gcc-linux/source/tools/SimpleExamples/comp_tool.cpp)** | **Core Logic**: Instrumentation and analysis code. |
| **[`test_app.sh`](file:///home/kavy/Downloads/TB/compiler2/pin-external-4.1-99687-gd9b8f822c-gcc-linux/source/tools/SimpleExamples/test_app.sh)** | **Test Utility**: Compiles test apps with `-g` and `-fno-builtin`. |
| **[`testSuppa1.c`](file:///home/kavy/Downloads/TB/compiler2/pin-external-4.1-99687-gd9b8f822c-gcc-linux/source/tools/SimpleExamples/testSuppa1.c)** | **Test App 1**: Verifies metrics and `fgets` exclusion. |
| **[`testSuppa2.c`](file:///home/kavy/Downloads/TB/compiler2/pin-external-4.1-99687-gd9b8f822c-gcc-linux/source/tools/SimpleExamples/testSuppa2.c)** | **Test App 2**: Verifies alerts for multiple unsafe functions. |
| **[`makefile.rules`](file:///home/kavy/Downloads/TB/compiler2/pin-external-4.1-99687-gd9b8f822c-gcc-linux/source/tools/SimpleExamples/makefile.rules)** | **Build Config**: Tool compilation rules. |
| **[`verify_tool.py`](file:///home/kavy/Downloads/TB/compiler2/pin-external-4.1-99687-gd9b8f822c-gcc-linux/source/tools/SimpleExamples/verify_tool.py)** | **Automation**: Automated output validation script. |

## Quick Start

1. **Build the Tool**:
   ```bash
   make obj-intel64/comp_tool.so
   ```

2. **Run on a custom app**:
   ```bash
   ./test_app.sh your_app.c
   ```

3. **Check Results**:
   See `comp_tool.out` for detailed analysis and security alerts.
