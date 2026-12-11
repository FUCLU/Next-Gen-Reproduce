/* simple_add.c */
#include <stdio.h>

static inline int add(int a, int b) {
    return a + b;
}

static inline void print_result(int result) {
    printf("Result: %d\n", result);
}

static inline int compute_result(int mode, int a, int b) {
    switch (mode) {
        case 0:
            return add(a, b);
        case 1:
            return a - b;
        default:
            return 0;
    }
}

int main() {
    int x = 5, y = 7;
    int mode = 0;
    int result = compute_result(mode, x, y);
    print_result(result);
    return 0;
}