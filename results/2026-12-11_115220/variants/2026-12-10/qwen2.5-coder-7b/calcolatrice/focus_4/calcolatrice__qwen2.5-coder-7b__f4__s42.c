// calcolatrice.c
#include <stdio.h>
#include <math.h>

// Inline functions to perform calculations
static inline double add(double a, double b) {
    return a + b;
}

static inline double subtract(double a, double b) {
    return a - b;
}

static inline double multiply(double a, double b) {
    return a * b;
}

static inline double divide(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return a / b;
}

static inline double power(double base, double exponent) {
    return pow(base, exponent);
}

// Main function with different control flow and variable names
int main_calcolatrice() {
    int choice;
    double first_number, second_number;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &choice);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &first_number, &second_number);

    switch (choice) {
        case 1: printf("Risultato: %.2lf\n", add(first_number, second_number)); break;
        case 2: printf("Risultato: %.2lf\n", subtract(first_number, second_number)); break;
        case 3: printf("Risultato: %.2lf\n", multiply(first_number, second_number)); break;
        case 4: printf("Risultato: %.2lf\n", divide(first_number, second_number)); break;
        case 5: printf("Risultato: %.2lf\n", power(first_number, second_number)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}