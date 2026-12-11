/* calcolatrice.c */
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

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int scelta;
    double num1, num2;
    char buffer[100];
    double (*operazioni[5])(double, double) = {somma, sottrai, moltiplica, dividi, potenza};

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    fgets(buffer, sizeof(buffer), stdin);
    sscanf(buffer, "%d", &scelta);

    printf("Inserisci due numeri: ");
    fgets(buffer, sizeof(buffer), stdin);
    sscanf(buffer, "%lf %lf", &num1, &num2);

    if (scelta >= 1 && scelta <= 5) {
        double risultato = operazioni[scelta - 1](num1, num2);
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif