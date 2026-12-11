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

double potenza(double base_val, double esponente_val) {
    return pow(base_val, esponente_val);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    long opzione;
    double valore1, valore2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%ld", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &valore1, &valore2);

    while (1) {
        if (opzione == 1) {
            printf("Risultato: %.2lf\n", somma(valore1, valore2));
            break;
        }
        if (opzione == 2) {
            printf("Risultato: %.2lf\n", sottrai(valore1, valore2));
            break;
        }
        if (opzione == 3) {
            printf("Risultato: %.2lf\n", moltiplica(valore1, valore2));
            break;
        }
        if (opzione == 4) {
            printf("Risultato: %.2lf\n", dividi(valore1, valore2));
            break;
        }
        if (opzione == 5) {
            printf("Risultato: %.2lf\n", potenza(valore1, valore2));
            break;
        }
        printf("Scelta non valida!\n");
        break;
    }

    return 0;
}
#endif