#include <stdio.h>

int add(int a, int b) {
    int operands[2];
    int partial[2];
    int i;

    operands[0] = a;
    operands[1] = b;

    partial[1] = operands[1];
    for (i = 1; i > 0; i--) {
        partial[i - 1] = partial[i] + operands[i - 1];
    }

    return partial[0];
}

int main() {
    int operands[2];
    int result[1];

    operands[0] = 5;
    operands[1] = 7;

    result[0] = add(operands[0], operands[1]);

    printf("Result: %d\n", result[0]);
    return 0;
}