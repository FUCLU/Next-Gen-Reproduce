#include <stdio.h>

void compute_sum_via_bits(int values[], int count, int output[]) {
    int bitwise_or = 0;
    int bitwise_and = ~0;
    int index = count - 1;

    while (index >= 0) {
        bitwise_or |= values[index];
        bitwise_and &= values[index];
        --index;
    }

    output[0] = bitwise_or + bitwise_and;
}

int main(void) {
    int numbers[2] = {5, 7};
    int answer[1];

    compute_sum_via_bits(numbers, 2, answer);
    printf("Result: %d\n", answer[0]);

    return 0;
}