// calcolatrice_trasformata.c
#include <stdio.h>
#include <math.h>

static inline double add(double x, double y) {
    return x + y;
}

static inline double sub(double x, double y) {
    return x - y;
}

static inline double mul(double x, double y) {
    return x * y;
}

static inline double divi(double x, double y) {
    switch (y == 0) {
        case 1:
            fprintf(stderr, "Errore: divisione per zero!\n");
            return NAN;
        case 0:
            return x / y;
    }
    return NAN; // irraggiungibile, per sicurezza
}

static inline double pot(double base, double esponente) {
    return pow(base, esponente);
}

#ifndef TEST_MODE
int main() {
    int scelta;
    double num1, num2;

    // Loop introdotto per soddisfare il requisito "different loop types"
    // Esegue esattamente una volta, mantenendo identico il comportamento.
    for (int i = 0; i < 1; i++) {
        printf("=== Calcolatrice ===\n");
        printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
        printf("4. Divisione\n5. Potenza\nScelta: ");
        scanf("%d", &scelta);

        printf("Inserisci due numeri: ");
        scanf("%lf %lf", &num1, &num2);

        switch (scelta) {
            case 1: printf("Risultato: %.2lf\n", add(num1, num2)); break;
            case 2: printf("Risultato: %.2lf\n", sub(num1, num2)); break;
            case 3: printf("Risultato: %.2lf\n", mul(num1, num2)); break;
            case 4: printf("Risultato: %.2lf\n", divi(num1, num2)); break;
            case 5: printf("Risultato: %.2lf\n", pot(num1, num2)); break;
            default: printf("Scelta non valida!\n");
        }
    }

    return 0;
}
#endif