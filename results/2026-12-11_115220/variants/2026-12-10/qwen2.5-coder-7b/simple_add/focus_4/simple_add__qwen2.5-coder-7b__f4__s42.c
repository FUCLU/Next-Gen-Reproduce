#include <stdio.h>

// Inline function for addition
static inline int add(int a, int b) {
    return a + b;
}

int main() {
    int num1 = 5, num2 = 7;
    int output = add(num1, num2);
    printf("Result: %d\n", output);
    return 0;
}