#include <stdio.h>

int add(int a, int b) {
    int terms[2] = {a, b};
    int sum[1] = {0};

    for (int i = (int)(sizeof terms / sizeof terms[0]) - 1; i >= 0; --i) {
        sum[0] += terms[i];
    }

    return sum[0];
}

int main() {
    int operands[2] = {5, 7};
    int result_buffer[1] = {0};

    result_buffer[0] = add(operands[0], operands[1]);
    printf("Result: %d\n", result_buffer[0]);

    return 0;
}