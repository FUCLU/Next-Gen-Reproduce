// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double a, double b) {
    return a + b;
}

double sottrai(double a, double b) {
    return a - b;
}

double moltiplica(double a, double b) {
    return a * b;
}

double dividi(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return a / b;
}

double potenza(double base, double esponente) {
    return pow(base, esponente);
}

// Helper function to handle user input
void getUserInput(int *scelta, double *num1, double *num2) {
    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", num1, num2);
}

// Helper function to perform the calculation based on user choice
double performCalculation(int scelta, double num1, double num2) {
    switch (scelta) {
        case 1: return somma(num1, num2);
        case 2: return sottrai(num1, num2);
        case 3: return moltiplica(num1, num2);
        case 4: return dividi(num1, num2);
        case 5: return potenza(num1, num2);
        default: {
            printf("Scelta non valida!\n");
            return NAN;
        }
    }
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int scelta;
    double num1, num2;

    getUserInput(&scelta, &num1, &num2);
    double result = performCalculation(scelta, num1, num2);

    if (!isnan(result)) {
        printf("Risultato: %.2lf\n", result);
    }

    return 0;
}
#endif