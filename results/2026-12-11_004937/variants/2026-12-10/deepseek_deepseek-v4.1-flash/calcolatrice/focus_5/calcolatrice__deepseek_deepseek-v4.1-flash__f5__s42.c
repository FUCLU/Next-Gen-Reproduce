// calcolatrice.c
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

double somma(double primo, double secondo) {
    return primo + secondo;
}

double sottrai(double primo, double secondo) {
    return primo - secondo;
}

double moltiplica(double primo, double secondo) {
    return primo * secondo;
}

double dividi(double dividendo, double divisore) {
    if (divisore == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return dividendo / divisore;
}

double potenza(double base, double esponente) {
    return pow(base, esponente);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int *pChoice = malloc(sizeof(int));
    double *pOperand1 = malloc(sizeof(double));
    double *pOperand2 = malloc(sizeof(double));
    if (!pChoice || !pOperand1 || !pOperand2) {
        return 1;
    }

    do {
        printf("=== Calcolatrice ===\n");
        printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
        printf("4. Divisione\n5. Potenza\nScelta: ");
        scanf("%d", pChoice);

        printf("Inserisci due numeri: ");
        scanf("%lf %lf", pOperand1, pOperand2);

        double (*operazioni[])(double, double) = {NULL, somma, sottrai, moltiplica, dividi, potenza};
        double (*op)(double, double) = NULL;
        if (*pChoice >= 1 && *pChoice <= 5) {
            op = *(operazioni + *pChoice);  // pointer arithmetic instead of array indexing
        }

        if (op != NULL) {
            printf("Risultato: %.2lf\n", op(*pOperand1, *pOperand2));
        } else {
            printf("Scelta non valida!\n");
        }
    } while (0);

    free(pChoice);
    free(pOperand1);
    free(pOperand2);
    return 0;
}
#endif