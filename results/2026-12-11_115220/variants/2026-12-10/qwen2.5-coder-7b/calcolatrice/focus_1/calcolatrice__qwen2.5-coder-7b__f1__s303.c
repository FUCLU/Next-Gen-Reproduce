// calcolatrice.c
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
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return a / b;
}

double calculatePower(double base, double exponent) {
    return pow(base, exponent);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int choice;
    double firstNumber, secondNumber;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &choice);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &firstNumber, &secondNumber);

    while (choice < 1 || choice > 5) {
        printf("Scelta non valida! Ripeti la scelta: ");
        scanf("%d", &choice);
    }

    switch (choice) {
        case 1: printf("Risultato: %.2lf\n", calculateSum(firstNumber, secondNumber)); break;
        case 2: printf("Risultato: %.2lf\n", calculateDifference(firstNumber, secondNumber)); break;
        case 3: printf("Risultato: %.2lf\n", calculateProduct(firstNumber, secondNumber)); break;
        case 4: printf("Risultato: %.2lf\n", calculateQuotient(firstNumber, secondNumber)); break;
        case 5: printf("Risultato: %.2lf\n", calculatePower(firstNumber, secondNumber)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif