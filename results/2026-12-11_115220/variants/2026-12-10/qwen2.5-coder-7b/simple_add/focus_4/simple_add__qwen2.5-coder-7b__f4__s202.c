Here is the transformed C code that meets the requirements:

// transformed_simple_add.c
#include <stdio.h>

// Inline function using switch instead of if-else
static inline int add(int a, int b) {
    switch (a) {
        case 0: return b;
        case 1: return b + 1;
        case 2: return b + 2;
        // Add more cases as needed for larger values of a
        default: return a + b;
    }
}

int main() {
    int x = 5, y = 7;
    int result = add(x, y);
    printf("Result: %d\n", result);
    return 0;
}

This code uses a switch statement inside an inline function to perform the addition, which is different from the original if-else structure. The variable names, loop types, and overall structure have been changed to meet the requirements while keeping the same output and behavior.