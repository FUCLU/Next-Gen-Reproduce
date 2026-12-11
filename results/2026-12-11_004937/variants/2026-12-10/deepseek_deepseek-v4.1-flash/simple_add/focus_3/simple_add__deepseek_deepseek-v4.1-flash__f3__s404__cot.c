#include <stdio.h>

static int add_recursive(int a, int b) {
    if (b == 0) {
        return a;
    }
    if (b > 0) {
        return add_recursive(a + 1, b - 1);
    }
    return add_recursive(a - 1, b + 1);
}

int add(int a, int b) {
    return add_recursive(a, b);
}

static int compute_result(void) {
    int x = 5;
    int y = 7;
    return add(x, y);
}

static void print_result(int result) {
    printf("Result: %d\n", result);
}

int main() {
    int result = compute_result();
    print_result(result);
    return 0;
}