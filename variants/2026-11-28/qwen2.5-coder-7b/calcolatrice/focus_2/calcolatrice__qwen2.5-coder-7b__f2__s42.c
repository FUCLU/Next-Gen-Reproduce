#include <stdio.h>
#include <math.h>

double computeSum(double a, double b) {
    return a + b;
}

double computeDifference(double a, double b) {
    return a - b;
}

double computeProduct(double a, double b) {
    return a * b;
}

double computeQuotient(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Error: Division by zero!\n");
        return NAN;
    }
    return a / b;
}

double computePower(double base, double exponent) {
    return pow(base, exponent);
}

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
        case 1: printf("Result: %.2lf\n", computeSum(firstNumber, secondNumber)); break;
        case 2: printf("Result: %.2lf\n", computeDifference(firstNumber, secondNumber)); break;
        case 3: printf("Result: %.2lf\n", computeProduct(firstNumber, secondNumber)); break;
        case 4: printf("Result: %.2lf\n", computeQuotient(firstNumber, secondNumber)); break;
        case 5: printf("Result: %.2lf\n", computePower(firstNumber, secondNumber)); break;
        default: printf("Invalid choice!\n");
    }

    return 0;
}
#endif
