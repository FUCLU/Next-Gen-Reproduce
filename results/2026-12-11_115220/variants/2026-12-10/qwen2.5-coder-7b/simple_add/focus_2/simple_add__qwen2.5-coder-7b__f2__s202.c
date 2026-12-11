// transformed_add.c
#include <stdio.h>

int sum(int a, int b) {
    return a + b;
}

int main() {
    int num1 = 5, num2 = 7;
    int outcome = sum(num1, num2);
    printf("Outcome: %d\n", outcome);
    return 0;
}