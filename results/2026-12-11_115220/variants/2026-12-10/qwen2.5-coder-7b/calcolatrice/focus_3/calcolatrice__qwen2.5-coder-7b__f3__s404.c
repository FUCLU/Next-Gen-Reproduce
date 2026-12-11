#include <stdio.h>
#include <math.h>
#include <stdbool.h>

// Helper functions for recursive computation
double recursiveAdd(double a, double b) {
    if (b == 0) return a;
    return recursiveAdd(a + 1, b - 1);
}

double recursiveSubtract(double a, double b) {
    if (b == 0) return a;
    return recursiveSubtract(a - 1, b - 1);
}

double recursiveMultiply(double a, double b) {
    if (b == 0) return 0;
    return a + recursiveMultiply(a, b - 1);
}

double recursiveDivide(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    if (a < b) return 0;
    return 1 + recursiveDivide(a - b, b);
}

double recursivePower(double base, double exponent) {
    if (exponent == 0) return 1;
    return base * recursivePower(base, exponent - 1);
}

// Main function
int main() {
    int choice;
    double num1, num2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &choice);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &num1, &num2);

    switch (choice) {
        case 1: printf("Risultato: %.2lf\n", recursiveAdd(num1, num2)); break;
        case 2: printf("Risultato: %.2lf\n", recursiveSubtract(num1, num2)); break;
        case 3: printf("Risultato: %.2lf\n", recursiveMultiply(num1, num2)); break;
        case 4: printf("Risultato: %.2lf\n", recursiveDivide(num1, num2)); break;
        case 5: printf("Risultato: %.2lf\n", recursivePower(num1, num2)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}