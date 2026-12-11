// simple_add.c
#include <stdio.h>

static inline int add(int a, int b) {
    return a + b;
}

int main() {
    int x = 5, y = 7;
    int result = add(x, y);

    switch (result) {
        case 12:
            printf("Result: %d\n", result);
            break;
        default:
            printf("Unexpected result: %d\n", result);
            break;
    }

    return 0;
}