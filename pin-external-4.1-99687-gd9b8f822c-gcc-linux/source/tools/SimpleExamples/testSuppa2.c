#include <stdio.h>
#include <string.h>
#include <stdarg.h>

// Helper function to trigger vsprintf
void trigger_vsprintf(char *buffer, const char *format, ...) {
    va_list args;
    va_start(args, format);
    // 1. UNSAFE: vsprintf
    vsprintf(buffer, format, args); 
    va_end(args);
}

int main() {
    char dest[100];
    char src[] = "PinTool";
    char append[] = " Testing";
    char buffer[200];

    printf("Executing unsafe functions...\n");

    // 2. UNSAFE: strcpy
    strcpy(dest, src);
    
    // 3. UNSAFE: strcat
    strcat(dest, append);
    
    // 4. UNSAFE: sprintf
    sprintf(buffer, "Formatted string: %s", dest);
    
    // Triggering vsprintf
    trigger_vsprintf(buffer, "Variadic test: %s %d", dest, 123);

    // 5. UNSAFE: gets (Will wait for your input)
    printf("Please press ENTER to trigger gets(): ");
    gets(buffer);

    printf("\nAll unsafe functions executed successfully!\n");
    return 0;
}