#include <stdio.h>

static inline int add_inline(int lhs, int rhs) {
    return lhs + rhs;
}

int main(void) {
    int first = 5, second = 7;
    int total = 0;
    int operation = 1; // 1 for addition

    switch (operation) {
        case 1: {
            total = first;
            for (int i = 0; i < second; i++) {
                total = add_inline(total, 1);
            }
            break;
        }
        default:
            total = 0;
            break;
    }

    printf("Result: %d\n", total);
    return 0;
}