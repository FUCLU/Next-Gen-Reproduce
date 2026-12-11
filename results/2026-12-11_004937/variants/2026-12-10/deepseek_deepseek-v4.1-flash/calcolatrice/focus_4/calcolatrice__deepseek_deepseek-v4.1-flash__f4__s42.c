// calcolatrice.c
#include <stdio.h>
#include <math.h>

static inline double addizione(double x, double y) {
    return x + y;
}

static inline double sottrazione(double x, double y) {
    return x - y;
}

static inline double moltiplicazione(double x, double y) {
    return x * y;
}

static inline double divisione(double x, double y) {
    switch (y == 0.0) {
        case 1:
            fprintf(stderr, "Errore: divisione per zero!\n");
            return NAN;
        default:
            return x / y;
    }
}

static inline double elevamento(double base, double esponente) {
    return pow(base, esponente);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int opzione;
    double valore1, valore2;
    int esegui = 1;

    do {
        printf("=== Calcolatrice ===\n");
        printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
        printf("4. Divisione\n5. Potenza\nScelta: ");
        scanf("%d", &opzione);

        printf("Inserisci due numeri: ");
        scanf("%lf %lf", &valore1, &valore2);

        switch (opzione) {
            case 1: printf("Risultato: %.2lf\n", addizione(valore1, valore2)); break;
            case 2: printf("Risultato: %.2lf\n", sottrazione(valore1, valore2)); break;
            case 3: printf("Risultato: %.2lf\n", moltiplicazione(valore1, valore2)); break;
            case 4: printf("Risultato: %.2lf\n", divisione(valore1, valore2)); break;
            case 5: printf("Risultato: %.2lf\n", elevamento(valore1, valore2)); break;
            default: printf("Scelta non valida!\n");
        }

        esegui = 0;
    } while (esegui);

    return 0;
}
#endif