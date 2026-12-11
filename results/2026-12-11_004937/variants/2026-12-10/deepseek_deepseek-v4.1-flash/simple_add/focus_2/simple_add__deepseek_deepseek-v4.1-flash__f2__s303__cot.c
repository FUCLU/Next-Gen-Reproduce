#include <stdio.h>

int add(int a, int b) {
    int operands[2];
    operands[0] = a;
    operands[1] = b;

    int partial[2];
    partial[0] = 0;
    partial[1] = 0;

    int i = 1;
    while (i >= 0) {
        partial[i] = operands[i] + (i == 1 ? 0 : partial[1]);
        --i;
    }

    return partial[0];
}

int main() {
    int lhs = 5;
    int rhs = 7;

    int args[2];
    args[0] = lhs;
    args[1] = rhs;

    int sum = add(args[0], args[1]);
    printf("Result: %d\n", sum);
    return 0;
}