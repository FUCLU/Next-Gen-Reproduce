#include <stdio.h>

int add(int a, int b) {
    int operands[2];
    int sums[2];

    operands[0] = a;
    operands[1] = b;

    sums[1] = operands[1];
    for (int i = 1; i > 0; i--) {
        sums[i - 1] = operands[i - 1] + sums[i];
    }

    return sums[0];
}

int main() {
    int values[2] = {5, 7};
    int result = add(values[0], values[1]);
    printf("Result: %d\n", result);
    return 0;
}