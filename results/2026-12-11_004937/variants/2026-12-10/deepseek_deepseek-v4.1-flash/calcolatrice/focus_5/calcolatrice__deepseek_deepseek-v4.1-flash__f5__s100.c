// calcolatrice.c
#include <stdio.h>
#include <math.h>
#include <stddef.h>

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

double potenza(double base, double esponente) {
    return pow(base, esponente);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main(void) {
    int scelta;
    double num1, num2;
    int *p_scelta = &scelta;
    double *p_num1 = &num1;
    double *p_num2 = &num2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", p_scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", p_num1, p_num2);

    double (*operazioni[5])(double, double) = {
        somma, sottrai, moltiplica, dividi, potenza
    };
    double (*p_ops)(double, double) = NULL;
    int indice;

    for (indice = 0; indice < 5; indice++) {
        if (indice + 1 == *p_scelta) {
            p_ops = *(operazioni + indice);
            break;
        }
    }

    if (p_ops != NULL) {
        printf("Risultato: %.2lf\n", p_ops(*p_num1, *p_num2));
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif