// transformed_add.c
#include <stdio.h>

static inline int sum_values(int lhs, int rhs) {
    return lhs + rhs;
}

int main(void) {
    int first = 5, second = 7;
    int outcome = 0;
    int selector = 1;
    int pass = 0;

    do {
        switch (selector) {
            case 1:
                outcome = sum_values(first, second);
                break;
            default:
                outcome = 0;
                break;
        }
        pass++;
    } while (pass < 1);

    printf("Result: %d\n", outcome);
    return 0;
}