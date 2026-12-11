#include <stdio.h>
#include <math.h>

double addition(double a, double b) {
    return a + b;
}

double subtraction(double a, double b) {
    return a - b;
}

double multiplication(double a, double b) {
    return a * b;
}

double division(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Error: division by zero!\n");
        return NAN;
    }
    return a / b;
}

double exponentiation(double base, double exponent) {
    return pow(base, exponent);
}

// The main function is compiled only if you are not running tests
#ifndef TEST_MODE
int main() {
    int choice;
    double firstNumber, secondNumber;

    printf("=== Calculator ===\n");
    printf("1. Addition\n2. Subtraction\n3. Multiplication\n");
    printf("4. Division\n5. Exponentiation\nChoice: ");
    scanf("%d", &choice);

    printf("Enter two numbers: ");
    scanf("%lf %lf", &firstNumber, &secondNumber);

    switch (choice) {
        case 1: printf("Result: %.2lf\n", addition(firstNumber, secondNumber)); break;
        case 2: printf("Result: %.2lf\n", subtraction(firstNumber, secondNumber)); break;
        case 3: printf("Result: %.2lf\n", multiplication(firstNumber, secondNumber)); break;
        case 4: printf("Result: %.2lf\n", division(firstNumber, secondNumber)); break;
        case 5: printf("Result: %.2lf\n", exponentiation(firstNumber, secondNumber)); break;
        default: printf("Invalid choice!\n");
    }

    return 0;
}
#endif