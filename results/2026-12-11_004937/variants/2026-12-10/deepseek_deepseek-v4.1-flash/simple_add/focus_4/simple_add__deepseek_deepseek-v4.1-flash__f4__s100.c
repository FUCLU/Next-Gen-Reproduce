// transformed_add.c
#include <stdio.h>

static inline int add_inline(int lhs, int rhs) {
    int total = lhs;
    int counter = 0;
    int step;
    int limit;

    switch (rhs >= 0) {
        case 1:
            step = 1;
            limit = rhs;
            break;
        default:
            step = -1;
            limit = -rhs;
            break;
    }

    for (; counter < limit; ++counter) {
        switch (step) {
            case 1:
                total += 1;
                break;
            case -1:
                total -= 1;
                break;
            default:
                break;
        }
    }

    return total;
}

int main(void) {
    int alpha = 5, beta = 7;
    int outcome = 0;
    int flag = 0;

    while (flag < 1) {
        outcome = add_inline(alpha, beta);
        ++flag;
    }

    printf("Result: %d\n", outcome);
    return 0;
}