// transformed_add.c
#include <stdio.h>

int sum(int a, int b) {
    return a + b;
}

int main() {
    int firstValue = 5, secondValue = 7;
    int outcome = sum(firstValue, secondValue);
    printf("Outcome: %d\n", outcome);
    return 0;
}