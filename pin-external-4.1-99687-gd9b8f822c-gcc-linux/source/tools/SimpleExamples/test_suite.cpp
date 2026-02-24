#include <iostream>
#include <vector>
#include <cstring>
#include <cstdio>

// A simple function to test call/ret and branch counting
int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

// Function to test memory reads and writes
void memory_ops(int* arr, int size) {
    for (int i = 0; i < size; ++i) {
        arr[i] = i * 2; // Write
    }
    int sum = 0;
    for (int i = 0; i < size; ++i) {
        sum += arr[i]; // Read
    }
    printf("Sum: %d\n", sum);
}

// Function to test unsafe string functions
void unsafe_stuff() {
    char src[] = "Danger! Unsafe string operation.";
    char dest[100];
    
    // Test strcpy
    strcpy(dest, src);
    printf("strcpy: %s\n", dest);
    
    // Test strcat
    strcat(dest, " - and more danger!");
    printf("strcat: %s\n", dest);
    
    // Test sprintf
    char buf[100];
    sprintf(buf, "Value: %d", 42);
    printf("sprintf: %s\n", buf);
}

int main() {
    printf("Starting Test Suite...\n");

    // Exercise Fibonacci (recursive calls, branches)
    int f = fibonacci(10);
    printf("Fibonacci(10) = %d\n", f);

    // Exercise Memory Operations
    const int size = 1000;
    int* arr = new int[size];
    memory_ops(arr, size);
    delete[] arr;

    // Exercise Unsafe Functions
    unsafe_stuff();

    printf("Test Suite Completed.\n");
    return 0;
}
