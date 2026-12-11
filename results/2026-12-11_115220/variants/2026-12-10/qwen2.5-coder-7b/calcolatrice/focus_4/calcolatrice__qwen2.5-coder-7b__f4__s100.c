// calcolatrice.c
#include <stdio.h>
#include <math.h>

// Inline functions for better performance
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

#ifndef TEST_MODE
int main() {
    int operation;
    double firstNumber, secondNumber;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &operation);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &firstNumber, &secondNumber);

    switch (operation) {
        case 1: printf("Risultato: %.2lf\n", add(firstNumber, secondNumber)); break;
        case 2: printf("Risultato: %.2lf\n", subtract(firstNumber, secondNumber)); break;
        case 3: printf("Risultato: %.2lf\n", multiply(firstNumber, secondNumber)); break;
        case 4: printf("Risultato: %.2lf\n", divide(firstNumber, secondNumber)); break;
        case 5: printf("Risultato: %.2lf\n", power(firstNumber, secondNumber)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif