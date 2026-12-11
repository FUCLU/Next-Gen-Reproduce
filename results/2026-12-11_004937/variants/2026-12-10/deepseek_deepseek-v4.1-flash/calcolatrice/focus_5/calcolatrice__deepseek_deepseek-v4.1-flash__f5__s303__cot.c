#include <stdio.h>
#include <stdlib.h>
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
int main() {
    int scelta;
    double *numeri = malloc(2 * sizeof(double));
    double locali[2];
    int allocato = 0;
    if (numeri == NULL) {
        numeri = locali;
    } else {
        allocato = 1;
    }

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    double *p = numeri;
    scanf("%lf %lf", p, p + 1);

    switch (scelta) {
        case 1: printf("Risultato: %.2lf\n", somma(*p, *(p + 1))); break;
        case 2: printf("Risultato: %.2lf\n", sottrai(*p, *(p + 1))); break;
        case 3: printf("Risultato: %.2lf\n", moltiplica(*p, *(p + 1))); break;
        case 4: printf("Risultato: %.2lf\n", dividi(*p, *(p + 1))); break;
        case 5: printf("Risultato: %.2lf\n", potenza(*p, *(p + 1))); break;
        default: printf("Scelta non valida!\n");
    }

    if (allocato) {
        free(numeri);
    }
    return 0;
}
#endif