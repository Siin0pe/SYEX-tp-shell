#include <stdio.h>
#include <stdlib.h>


int main() {
    char* res = getenv("V");
    if (res == NULL) {
        printf("V is undefined\n");
    } else {
        printf("V = %s\n", res);
    }
    return 0;
}

