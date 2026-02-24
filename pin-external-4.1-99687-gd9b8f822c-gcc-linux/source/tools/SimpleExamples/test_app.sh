#!/bin/bash

# Check if a file was provided
if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <source_file.c or source_file.cpp>"
    exit 1
fi

SOURCE_FILE=$1
# Get filename without extension
BASENAME=$(basename "$SOURCE_FILE")
FILENAME="${BASENAME%.*}"
EXTENSION="${BASENAME##*.}"

# Determine compiler based on extension
if [ "$EXTENSION" == "c" ]; then
    COMPILER="gcc"
elif [ "$EXTENSION" == "cpp" ] || [ "$EXTENSION" == "cc" ]; then
    COMPILER="g++"
else
    echo "Error: File must have .c or .cpp extension."
    exit 1
fi

# 1. Compile the source file
echo "--- Compiling $SOURCE_FILE ---"
$COMPILER -g -fno-builtin -o "$FILENAME" "$SOURCE_FILE"
if [ $? -ne 0 ]; then
    echo "Error: Compilation failed."
    exit 1
fi

# 2. Run Pin tool
echo "--- Running Pin Tool on $FILENAME ---"
../../../pin -t obj-intel64/comp_tool.so -- ./"$FILENAME"
if [ $? -ne 0 ]; then
    echo "Error: Pin execution failed."
    exit 1
fi

# 3. Success notification
echo "--- Success ---"
echo "Analysis results saved in: comp_tool.out"
echo "Top 10 Opcodes:"
grep -A 11 "Top 10 Frequent Instructions" comp_tool.out | tail -n 11
echo "----------------"
grep "\[Alert\]" comp_tool.out && echo "Alerts found!" || echo "No security alerts found."
echo "----------------"

# Optional: cleanup binary
# rm "$FILENAME"
