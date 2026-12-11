/* simple_add.c */
#include <stdio.h>

static inline int add(int a, int b) {
    return a + b;
}

static inline int compute(int op, int a, int b) {
    int result = 0;

    switch (op) {
        case 0:
            result = add(a, b);
            break;
        default:
            result = add(a, b);
            break;
    }

    return result;
}

int main(void) {
    int x = 5, y = 7;
    int result = compute(0, x, y);

    printf("Result: %d\n", result);
    return 0;
}