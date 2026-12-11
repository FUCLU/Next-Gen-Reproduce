// calcolatrice.c
#include <stdio.h>
#include <math.h>

inline double add(double a, double b) {
    return a + b;
}

inline double subtract(double a, double b) {
    return a - b;
}

inline double multiply(double a, double b) {
    return a * b;
}

inline double divide(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Error: division by zero!\n");
        return NAN;
    }
    return a / b;
}

inline double power(double base, double exponent) {
    return pow(base, exponent);
}

// The main function is only compiled if not in TEST_MODE
#ifndef TEST_MODE
int main() {
    int choice;
    double number1, number2;

    printf("=== Calculator ===\n");
    printf("1. Addition\n2. Subtraction\n3. Multiplication\n");
    printf("4. Division\n5. Power\nChoice: ");
    scanf("%d", &choice);

    printf("Enter two numbers: ");
    scanf("%lf %lf", &number1, &number2);

    switch (choice) {
        case 1: printf("Result: %.2lf\n", add(number1, number2)); break;
        case 2: printf("Result: %.2lf\n", subtract(number1, number2)); break;
        case 3: printf("Result: %.2lf\n", multiply(number1, number2)); break;
        case 4: printf("Result: %.2lf\n", divide(number1, number2)); break;
        case 5: printf("Result: %.2lf\n", power(number1, number2)); break;
        default: printf("Invalid choice!\n");
    }

    return 0;
}
#endif