#include <stdio.h>
#include <math.h>

double calculateSum(double a, double b) {
    return a + b;
}

double calculateDifference(double a, double b) {
    return a - b;
}

double calculateProduct(double a, double b) {
    return a * b;
}

double calculateQuotient(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Error: Division by zero!\n");
        return NAN;
    }
    return a / b;
}

double calculatePower(double base, double exponent) {
    return pow(base, exponent);
}

// Main function is compiled only if not in TEST_MODE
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

    while (choice < 1 || choice > 5) {
        printf("Invalid choice! Please enter a number between 1 and 5.\n");
        printf("Choice: ");
        scanf("%d", &choice);
    }

    switch (choice) {
        case 1: printf("Result: %.2lf\n", calculateSum(firstNumber, secondNumber)); break;
        case 2: printf("Result: %.2lf\n", calculateDifference(firstNumber, secondNumber)); break;
        case 3: printf("Result: %.2lf\n", calculateProduct(firstNumber, secondNumber)); break;
        case 4: printf("Result: %.2lf\n", calculateQuotient(firstNumber, secondNumber)); break;
        case 5: printf("Result: %.2lf\n", calculatePower(firstNumber, secondNumber)); break;
        default: printf("Invalid choice!\n");
    }

    return 0;
}
#endif
