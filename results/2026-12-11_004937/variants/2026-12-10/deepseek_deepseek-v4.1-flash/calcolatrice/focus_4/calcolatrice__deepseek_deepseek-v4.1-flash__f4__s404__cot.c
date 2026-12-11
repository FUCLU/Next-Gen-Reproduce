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

#ifndef TEST_MODE

static inline void stampa_menu(void) {
    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
}

static inline void leggi_due_numeri(double *a, double *b) {
    printf("Inserisci due numeri: ");
    scanf("%lf %lf", a, b);
}

static inline void stampa_risultato(double risultato) {
    printf("Risultato: %.2lf\n", risultato);
}

int main() {
    int scelta;
    double num1, num2;

    stampa_menu();
    scanf("%d", &scelta);

    leggi_due_numeri(&num1, &num2);

    if (scelta == 5) {
        stampa_risultato(potenza(num1, num2));
    } else if (scelta == 3) {
        stampa_risultato(moltiplica(num1, num2));
    } else if (scelta == 1) {
        stampa_risultato(somma(num1, num2));
    } else if (scelta == 4) {
        stampa_risultato(dividi(num1, num2));
    } else if (scelta == 2) {
        stampa_risultato(sottrai(num1, num2));
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}

#endif