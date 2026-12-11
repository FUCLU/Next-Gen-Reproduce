#include <stdio.h>
#include <math.h>
#include <stdlib.h>

double somma(double* a, double* b) {
    return *a + *b;
}

double sottrai(double* a, double* b) {
    return *a - *b;
}

double moltiplica(double* a, double* b) {
    return *a * *b;
}

double dividi(double* a, double* b) {
    if (*b == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return *a / *b;
}

double potenza(double* base, double* esponente) {
    return pow(*base, *esponente);
}

int main() {
    int scelta;
    double num1, num2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &num1, &num2);

    double (*operations[5])(double*, double*) = {somma, sottrai, moltiplica, dividi, potenza};
    char* operationNames[5] = {"Addizione", "Sottrazione", "Moltiplicazione", "Divisione", "Potenza"};

    if (scelta >= 1 && scelta <= 5) {
        double result = operations[scelta - 1](&num1, &num2);
        printf("Risultato: %.2lf\n", result);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}