// transformed_simple_add.c
#include <stdio.h>

int add(int *a, int *b) {
    return *a + *b;
}

int main() {
    int x = 5, y = 7;
    int result = add(&x, &y);
    printf("Result: %d\n", result);
    return 0;
}