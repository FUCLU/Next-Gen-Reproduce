/* calcolatrice.c - variante metamorfica C99 (equivalente dal punto di vista semantico) */
#include <stdio.h>
#include <math.h>

double somma(double x, double y) {
    return x + y;
}

double sottrai(double x, double y) {
    return x - y;
}

double moltiplica(double x, double y) {
    return x * y;
}

double dividi(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return x / y;
}

double potenza(double x, double y) {
    return pow(x, y);
}

/* Il main viene compilato solo se NON stai facendo i test */
#ifndef TEST_MODE
int main() {
    long voce_menu;
    double primo_numero, secondo_numero;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%ld", &voce_menu);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &primo_numero, &secondo_numero);

    do {
        switch (voce_menu) {
            case 1: printf("Risultato: %.2lf\n", somma(primo_numero, secondo_numero)); break;
            case 2: printf("Risultato: %.2lf\n", sottrai(primo_numero, secondo_numero)); break;
            case 3: printf("Risultato: %.2lf\n", moltiplica(primo_numero, secondo_numero)); break;
            case 4: printf("Risultato: %.2lf\n", dividi(primo_numero, secondo_numero)); break;
            case 5: printf("Risultato: %.2lf\n", potenza(primo_numero, secondo_numero)); break;
            default: printf("Scelta non valida!\n");
        }
    } while (0);

    return 0;
}
#endif