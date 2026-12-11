#include <stdio.h>

int sum(int *a, int *b) {
    return *a + *b;
}

int main(void) {
    int operands[2] = {5, 7};
    int *first = operands;
    int *second = operands + 1;
    int total = 0;
    int *p_total = &total;
    int counter = 0;

    do {
        *p_total = sum(first, second);
        counter++;
    } while (counter < 1);

    printf("Result: %d\n", *p_total);
    return 0;
}