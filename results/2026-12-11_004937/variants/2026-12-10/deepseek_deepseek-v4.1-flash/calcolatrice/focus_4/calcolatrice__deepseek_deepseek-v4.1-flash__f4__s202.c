// calcolatrice.c
#include <stdio.h>
#include <math.h>

static inline double somma(double addendo1, double addendo2) {
    return addendo1 + addendo2;
}

static inline double sottrai(double minuendo, double sottraendo) {
    return minuendo - sottraendo;
}

static inline double moltiplica(double fattore1, double fattore2) {
    return fattore1 * fattore2;
}

static inline double dividi(double numeratore, double denominatore) {
    switch (denominatore == 0) {
        case 1:
            fprintf(stderr, "Errore: divisione per zero!\n");
            return NAN;
        case 0:
            return numeratore / denominatore;
    }
    return NAN; // irraggiungibile, mantenuto per completezza
}

static inline double potenza(double base, double esponente) {
    return pow(base, esponente);
}

#ifndef TEST_MODE
int main() {
    int opzione;
    double valore1, valore2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &valore1, &valore2);

    switch (opzione) {
        case 1: printf("Risultato: %.2lf\n", somma(valore1, valore2)); break;
        case 2: printf("Risultato: %.2lf\n", sottrai(valore1, valore2)); break;
        case 3: printf("Risultato: %.2lf\n", moltiplica(valore1, valore2)); break;
        case 4: printf("Risultato: %.2lf\n", dividi(valore1, valore2)); break;
        case 5: printf("Risultato: %.2lf\n", potenza(valore1, valore2)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif