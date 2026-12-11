// calcolatrice.c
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

double potenza(double b, double e) {
    return pow(b, e);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    long opzione;
    double numero1, numero2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%ld", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &numero1, &numero2);

    switch (opzione) {
        case 1: printf("Risultato: %.2lf\n", somma(numero1, numero2)); break;
        case 2: printf("Risultato: %.2lf\n", sottrai(numero1, numero2)); break;
        case 3: printf("Risultato: %.2lf\n", moltiplica(numero1, numero2)); break;
        case 4: printf("Risultato: %.2lf\n", dividi(numero1, numero2)); break;
        case 5: printf("Risultato: %.2lf\n", potenza(numero1, numero2)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif