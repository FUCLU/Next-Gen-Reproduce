/* simple_add.c */
#include <stdio.h>

long compute_total(long augend, long addend) {
    long accumulator = 0;
    long iteration = 0;
    while (iteration < 1) {
        accumulator = augend + addend;
        iteration++;
    }
    return accumulator;
}

int main(void) {
    long first_operand = 5;
    long second_operand = 7;
    long final_result = compute_total(first_operand, second_operand);
    printf("Result: %ld\n", final_result);
    return 0;
}