// transformed_add.c
#include <stdio.h>

int add(int *a, int *b) {
    return *a + *b;
}

int main() {
    int x = 5, y = 7;
    int *ptr1 = &x;
    int *ptr2 = &y;
    int result = add(ptr1, ptr2);
    printf("Result: %d\n", result);
    return 0;
}