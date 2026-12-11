#include <stdio.h>

int sum_two(const int *base) {
    int acc = 0;
    int idx = 0;

    do {
        acc += *(base + idx);
        ++idx;
    } while (idx < 2);

    return acc;
}

int main(void) {
    int operands[2] = {5, 7};
    int *head = operands;
    int final_result = sum_two(head);

    printf("Result: %d\n", final_result);

    return 0;
}