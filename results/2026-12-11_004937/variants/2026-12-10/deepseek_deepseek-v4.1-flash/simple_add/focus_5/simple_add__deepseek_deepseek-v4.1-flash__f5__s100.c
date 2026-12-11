#include <stdio.h>

int add(int left, int right) {
    int operands[2];
    int *cursor = operands;

    *cursor = left;
    cursor++;
    *cursor = right;

    int total = 0;
    cursor = operands;
    int i;
    for (i = 0; i < 2; i++) {
        total += *cursor;
        cursor++;
    }

    return total;
}

int main(void) {
    int first = 5;
    int second = 7;
    int *pfirst = &first;
    int *psecond = &second;

    int sum = add(*pfirst, *psecond);

    printf("Result: %d\n", sum);
    return 0;
}