Here is the transformed code that meets all the requirements:

// transformed_add.c
#include <stdio.h>

inline int perform_operation(int a, int b, int operation) {
    switch(operation) {
        case 1: return a + b;
        default: return 0;
    }
}

int main() {
    int num1 = 5, num2 = 7;
    int operation = 1;
    int output = perform_operation(num1, num2, operation);
    printf("Output: %d\n", output);
    return 0;
}