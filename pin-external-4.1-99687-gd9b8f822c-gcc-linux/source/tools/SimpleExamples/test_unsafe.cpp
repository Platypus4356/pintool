#include <stdio.h>
#include <string.h>

int main() {
    char src[] = "Hello Pin!";
    char dest[20];
    strcpy(dest, src);
    printf("Copied: %s\n", dest);
    return 0;
}
