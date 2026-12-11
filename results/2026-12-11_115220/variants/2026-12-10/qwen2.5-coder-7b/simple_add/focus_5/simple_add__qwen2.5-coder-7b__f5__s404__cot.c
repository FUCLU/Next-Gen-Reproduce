// simple_add.c
#include <stdio.h>

int add(int a, int b) {
    return a + b;
}

int main() {
    int x = 5, y = 7;
    int result = add(x, y);
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "Result: %d\n", result);
    printf("%s", buffer);
    return 0;
}