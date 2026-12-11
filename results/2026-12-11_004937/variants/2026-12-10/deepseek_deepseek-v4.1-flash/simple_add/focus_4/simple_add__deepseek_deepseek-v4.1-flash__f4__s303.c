#include <stdio.h>

static inline int add_inline(int left, int right) {
    return left + right;
}

int main(void) {
    int alpha = 5, beta = 7;
    int total = 0;
    int step = 0;

    do {
        switch (step) {
            case 0:
                total = add_inline(alpha, beta);
                break;
            default:
                total = 0;
                break;
        }
        step++;
    } while (step < 1);

    printf("Result: %d\n", total);
    return 0;
}