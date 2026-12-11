#include <stdio.h>

int add_via_bits(int values[], int length) {
    int acc[1] = {0};

    for (int idx = length - 1; idx >= 0; --idx) {
        int a[1] = {acc[0]};
        int b[1] = {values[idx]};

        while (b[0] != 0) {
            int carry[1] = {a[0] & b[0]};
            a[0] = a[0] ^ b[0];
            b[0] = carry[0] << 1;
        }

        acc[0] = a[0];
    }

    return acc[0];
}

int main(void) {
    int operands[2] = {5, 7};
    int result[1];

    result[0] = add_via_bits(operands, 2);

    printf("Result: %d\n", result[0]);
    return 0;
}