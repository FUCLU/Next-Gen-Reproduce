#include <stdio.h>

static inline int add(int a, int b) {
    return a + b;
}

int main() {
    int x = 5, y = 7;
    int result = add(x, y);
    switch (1) {
        case 1:
            printf("Result: %d\n", result);
            break;
        default:
            break;
    }
    return 0;
}