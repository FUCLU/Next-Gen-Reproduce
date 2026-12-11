/* simple_add.c */
#include <stdio.h>

int add(int a, int b) {
    return a + b;
}

int compute_result(int a, int b) {
    return add(a, b);
}

int main() {
    int x = 5, y = 7;
    int result = compute_result(x, y);
    printf("Result: %d\n", result);
    return 0;
}