// transformed_simple_add.c
#include <stdio.h>

int add(int *a, int *b) {
    return *a + *b;
}

int main() {
    int num1 = 5, num2 = 7;
    int *ptr1 = &num1, *ptr2 = &num2;
    int sum = add(ptr1, ptr2);
    printf("Sum: %d\n", sum);
    return 0;
}