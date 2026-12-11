// calcolatrice_transformed.c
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

#ifndef TEST_MODE
int main() {
    int scelta;
    double numeri[2];

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    for (int i = 0; i < 2; i++) {
        scanf("%lf", &numeri[i]);
    }

    double risultato;
    switch (scelta) {
        case 1: risultato = addizione(numeri[0], numeri[1]); break;
        case 2: risultato = sottrazione(numeri[0], numeri[1]); break;
        case 3: risultato = moltiplicazione(numeri[0], numeri[1]); break;
        case 4: risultato = divisione(numeri[0], numeri[1]); break;
        case 5: risultato = potenza(numeri[0], numeri[1]); break;
        default: printf("Scelta non valida!\n"); return 1;
    }

    printf("Risultato: %.2lf\n", risultato);

    return 0;
}
#endif