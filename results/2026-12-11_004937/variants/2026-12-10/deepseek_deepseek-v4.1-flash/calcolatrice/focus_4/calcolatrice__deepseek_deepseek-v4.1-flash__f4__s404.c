// calcolatrice.c
#include <stdio.h>
#include <math.h>

extern inline double somma(double x, double y) {
    return x + y;
}

extern inline double sottrai(double x, double y) {
    return x - y;
}

extern inline double moltiplica(double x, double y) {
    return x * y;
}

extern inline double dividi(double x, double y) {
    switch (y == 0) {
        case 1:
            fprintf(stderr, "Errore: divisione per zero!\n");
            return NAN;
        case 0:
            return x / y;
        default:
            return x / y; // unreachable
    }
}

extern inline double potenza(double base, double esponente) {
    return pow(base, esponente);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int opzione;
    double valore1, valore2;

    const char *messaggi[] = {
        "=== Calcolatrice ===\n",
        "1. Addizione\n",
        "2. Sottrazione\n",
        "3. Moltiplicazione\n",
        "4. Divisione\n",
        "5. Potenza\n",
        "Scelta: "
    };
    int i = 0;
    while (i < 7) {
        printf("%s", messaggi[i]);
        i++;
    }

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