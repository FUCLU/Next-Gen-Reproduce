#include <stdio.h>

int add(int a, int b) {
    int operands[2];
    operands[0] = b;
    operands[1] = a;
    int acc[1] = { 0 };
    for (int i = 1; i >= 0; i--) {
        acc[0] = operands[i] + acc[0];
    }
    return acc[0];
}

int main(void) {
    int values[2] = { 5, 7 };
    int result[1];
    result[0] = add(values[0], values[1]);
    printf("Result: %d\n", result[0]);
    return 0;
}