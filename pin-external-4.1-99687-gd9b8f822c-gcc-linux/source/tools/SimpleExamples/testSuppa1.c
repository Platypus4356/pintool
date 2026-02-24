#include <stdio.h>
#include <string.h>

int main() {
    char src[50] = "Testing dynamic instrumentation";
    char dest[50];
    char buffer[100];

    printf("1. Executing strcpy (UNSAFE)...\n");
    strcpy(dest, src);

    // Create a temporary file to test fgets without pausing twice
    FILE *fp = fopen("dummy.txt", "w+");
    if (fp != NULL) {
        fputs("Some file data\n", fp);
        rewind(fp);
        
        printf("2. Executing fgets (SAFE)...\n");
        fgets(buffer, sizeof(buffer), fp);
        fclose(fp);
    }

    // gets() always reads from stdin, so it will wait for your input
    printf("3. Executing gets (UNSAFE). Please press ENTER to continue: ");
    gets(buffer);

    printf("Test complete!\n");
    return 0;
}