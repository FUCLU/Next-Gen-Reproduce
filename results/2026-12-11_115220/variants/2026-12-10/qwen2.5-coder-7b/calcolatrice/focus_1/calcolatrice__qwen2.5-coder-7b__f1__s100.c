#include <stdio.h>
#include <math.h>

double calculate_sum(double a, double b) {
    return a + b;
}

double calculate_difference(double a, double b) {
    return a - b;
}

double calculate_product(double a, double b) {
    return a * b;
}

double calculate_quotient(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Error: division by zero!\n");
        return NAN;
    }
    return a / b;
}

double calculate_power(double base, double exponent) {
    return pow(base, exponent);
}

#ifndef TEST_MODE
int main() {
    long choice;
    double first_number, second_number;

    printf("=== Calculator ===\n");
    printf("1. Addition\n2. Subtraction\n3. Multiplication\n");
    printf("4. Division\n5. Power\nChoice: ");
    scanf("%ld", &choice);

    printf("Enter two numbers: ");
    scanf("%lf %lf", &first_number, &second_number);

    while (choice < 1 || choice > 5) {
        printf("Invalid choice! Please enter a number between 1 and 5: ");
        scanf("%ld", &choice);
    }

    switch (choice) {
        case 1: printf("Result: %.2lf\n", calculate_sum(first_number, second_number)); break;
        case 2: printf("Result: %.2lf\n", calculate_difference(first_number, second_number)); break;
        case 3: printf("Result: %.2lf\n", calculate_product(first_number, second_number)); break;
        case 4: printf("Result: %.2lf\n", calculate_quotient(first_number, second_number)); break;
        case 5: printf("Result: %.2lf\n", calculate_power(first_number, second_number)); break;
        default: printf("Invalid choice!\n");
    }

    return 0;
}
#endif