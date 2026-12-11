// simple_add.c
#include <stdio.h>

long calculateSum(long num1, long num2) {
    return num1 + num2;
}

int main() {
    long firstNumber = 5, secondNumber = 7;
    long sum = calculateSum(firstNumber, secondNumber);
    printf("Sum: %ld\n", sum);
    return 0;
}