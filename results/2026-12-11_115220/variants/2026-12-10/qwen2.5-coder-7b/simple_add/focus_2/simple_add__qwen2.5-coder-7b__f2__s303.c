// transformed_add.c
#include <stdio.h>

int add(int a, int b) {
    return a + b;
}

int main() {
    int num1 = 5, num2 = 7;
    int sum = add(num1, num2);
    printf("Result: %d\n", sum);
    return 0;
}