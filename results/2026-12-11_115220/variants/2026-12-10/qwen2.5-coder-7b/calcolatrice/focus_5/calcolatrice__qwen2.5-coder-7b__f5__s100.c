#include <stdio.h>
#include <math.h>

double add(double a, double b) {
    return a + b;
}

double subtract(double a, double b) {
    return a - b;
}

double multiply(double a, double b) {
    return a * b;
}

double divide(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Error: division by zero!\n");
        return NAN;
    }
    return a / b;
}

double power(double base, double exponent) {
    return pow(base, exponent);
}

// The main function is only compiled if NOT in TEST_MODE
#ifndef TEST_MODE
int main() {
    int choice;
    double firstNumber, secondNumber;

    printf("=== Calculator ===\n");
    printf("1. Addition\n2. Subtraction\n3. Multiplication\n");
    printf("4. Division\n5. Power\nChoice: ");
    scanf("%d", &choice);

    printf("Enter two numbers: ");
    scanf("%lf %lf", &firstNumber, &secondNumber);

    switch (choice) {
        case 1: printf("Result: %.2lf\n", add(firstNumber, secondNumber)); break;
        case 2: printf("Result: %.2lf\n", subtract(firstNumber, secondNumber)); break;
        case 3: printf("Result: %.2lf\n", multiply(firstNumber, secondNumber)); break;
        case 4: printf("Result: %.2lf\n", divide(firstNumber, secondNumber)); break;
        case 5: printf("Result: %.2lf\n", power(firstNumber, secondNumber)); break;
        default: printf("Invalid choice!\n");
    }

    return 0;
}
#endif