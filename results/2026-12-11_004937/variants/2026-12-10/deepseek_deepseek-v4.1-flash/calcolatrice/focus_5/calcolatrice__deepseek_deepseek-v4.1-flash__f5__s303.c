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
typedef struct {
    int opzione;
    double primo;
    double secondo;
} DatiInput;

int main() {
    DatiInput dati;
    DatiInput *pDati = &dati;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &pDati->opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &pDati->primo, &pDati->secondo);

    double (*operazioni[])(double, double) = { somma, sottrai, moltiplica, dividi, potenza };
    double (*op)(double, double) = NULL;

    // Use a for loop to select the operation via pointer arithmetic
    for (int i = 0; i < 5; ++i) {
        if (i == pDati->opzione - 1) {
            op = *(operazioni + i);
            break;
        }
    }

    // Use a do-while loop to execute the operation once
    do {
        if (op != NULL) {
            printf("Risultato: %.2lf\n", op(pDati->primo, pDati->secondo));
        } else {
            printf("Scelta non valida!\n");
        }
    } while (0);

    return 0;
}
#endif