// simple_add_transformed.c
#include <stdio.h>

static inline int perform_add(int a, int b) {
    return a + b;
}

int execute_program() {
    int num1 = 5, num2 = 7;
    int sum = perform_add(num1, num2);
    printf("Result: %d\n", sum);
    return 0;
}

int main() {
    int status = execute_program();
    return status;
}