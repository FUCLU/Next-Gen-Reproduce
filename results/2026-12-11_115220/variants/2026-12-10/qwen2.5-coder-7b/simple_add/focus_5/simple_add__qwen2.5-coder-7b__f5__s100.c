// transformed_add.c
#include <stdio.h>

int add(int *a, int *b) {
    return *a + *b;
}

int main() {
    int x = 5, y = 7;
    int *p = &x, *q = &y;
    int result = add(p, q);
    printf("Result: %d\n", result);
    return 0;
}