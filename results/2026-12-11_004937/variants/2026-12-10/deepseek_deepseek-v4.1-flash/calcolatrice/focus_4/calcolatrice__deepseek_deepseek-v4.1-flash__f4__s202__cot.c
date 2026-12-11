/* calcolatrice.c — variante metamorfica C99, funzionalmente equivalente */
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

/* Helper: rende esplicito il predicato "divisore nullo" usato dal dispatch. */
static inline int divisore_nullo(double divisore) {
    return divisore == 0.0;
}

double dividi(double a, double b) {
    switch (divisore_nullo(b)) {
        case 1:
            fprintf(stderr, "Errore: divisione per zero!\n");
            return NAN;
        default:
            return a / b;
    }
}

double potenza(double base, double esponente) {
    return pow(base, esponente);
}

/* Il main viene compilato solo se NON stai facendo i test */
#ifndef TEST_MODE

static inline void stampa_intestazione(void) {
    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
}

static inline void stampa_risultato(double valore) {
    printf("Risultato: %.2lf\n", valore);
}

int main() {
    int opzione;
    double primo_numero, secondo_numero;

    stampa_intestazione();
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &primo_numero, &secondo_numero);

    if (opzione == 1) {
        stampa_risultato(somma(primo_numero, secondo_numero));
    } else if (opzione == 2) {
        stampa_risultato(sottrai(primo_numero, secondo_numero));
    } else if (opzione == 3) {
        stampa_risultato(moltiplica(primo_numero, secondo_numero));
    } else if (opzione == 4) {
        stampa_risultato(dividi(primo_numero, secondo_numero));
    } else if (opzione == 5) {
        stampa_risultato(potenza(primo_numero, secondo_numero));
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}

#endif