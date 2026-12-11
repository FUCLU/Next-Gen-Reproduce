// calcolatrice.c
#include <stdio.h>
#include <math.h>

double addizione(double a, double b) {
    return a + b;
}

double sottrazione(double a, double b) {
    return a - b;
}

double moltiplicazione(double a, double b) {
    return a * b;
}

double divisione(double a, double b) {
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
    int opzione;
    double primoNumero, secondoNumero;

    printf("=== Calcolatrice ===\n");
    printf("1. Somma\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nOpzione: ");
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &primoNumero, &secondoNumero);

    switch (opzione) {
        case 1: printf("Risultato: %.2lf\n", addizione(primoNumero, secondoNumero)); break;
        case 2: printf("Risultato: %.2lf\n", sottrazione(primoNumero, secondoNumero)); break;
        case 3: printf("Risultato: %.2lf\n", moltiplicazione(primoNumero, secondoNumero)); break;
        case 4: printf("Risultato: %.2lf\n", divisione(primoNumero, secondoNumero)); break;
        case 5: printf("Risultato: %.2lf\n", potenza(primoNumero, secondoNumero)); break;
        default: printf("Opzione non valida!\n");
    }

    return 0;
}
#endif