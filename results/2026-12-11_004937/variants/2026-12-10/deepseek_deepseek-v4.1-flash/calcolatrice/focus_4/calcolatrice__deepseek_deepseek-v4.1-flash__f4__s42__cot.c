/* calcolatrice.c — metamorphic C99 variant (semantics-preserving)
 *
 * Structural changes relative to the original:
 *   - main()'s switch(scelta) is rewritten as an if/else-if chain.
 *   - The independent branches are reordered (5,4,3,2,1); since scelta is an
 *     integer and the branches are mutually exclusive, behavior is identical.
 *   - dividi()'s zero guard is rewritten from if to switch(b == 0).
 *   - Small I/O routines are extracted as static inline helpers (strictly
 *     `static inline`, never bare `inline`, to stay link-safe under
 *     `gcc -O2 -std=c99`).
 */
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
    switch (b == 0) {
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

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE

static inline void stampa_intestazione(void) {
    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
}

static inline void stampa_risultato(double valore) {
    printf("Risultato: %.2lf\n", valore);
}

static inline void stampa_scelta_non_valida(void) {
    printf("Scelta non valida!\n");
}

int main() {
    int scelta;
    double num1, num2;

    stampa_intestazione();
    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &num1, &num2);

    if (scelta == 5) {
        stampa_risultato(potenza(num1, num2));
    } else if (scelta == 4) {
        stampa_risultato(dividi(num1, num2));
    } else if (scelta == 3) {
        stampa_risultato(moltiplica(num1, num2));
    } else if (scelta == 2) {
        stampa_risultato(sottrai(num1, num2));
    } else if (scelta == 1) {
        stampa_risultato(somma(num1, num2));
    } else {
        stampa_scelta_non_valida();
    }

    return 0;
}
#endif