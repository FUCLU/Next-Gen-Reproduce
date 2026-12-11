// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double *x, double *y) {
    return *x + *y;
}

double sottrai(double *x, double *y) {
    return *x - *y;
}

double moltiplica(double *x, double *y) {
    return (*x) * (*y);
}

double dividi(double *x, double *y) {
    if (*y == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return *x / *y;
}

double potenza(double *x, double *y) {
    return pow(*x, *y);
}

#ifndef TEST_MODE
int main() {
    int scelta_menu;
    int *p_scelta = &scelta_menu;
    double valore1, valore2;
    double *p_valore1 = &valore1;
    double *p_valore2 = &valore2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", p_scelta);

    int i;
    for (i = 0; i < 1; i++) {
        printf("Inserisci due numeri: ");
        scanf("%lf %lf", p_valore1, p_valore2);
    }

    switch (*p_scelta) {
        case 1: printf("Risultato: %.2lf\n", somma(p_valore1, p_valore2)); break;
        case 2: printf("Risultato: %.2lf\n", sottrai(p_valore1, p_valore2)); break;
        case 3: printf("Risultato: %.2lf\n", moltiplica(p_valore1, p_valore2)); break;
        case 4: printf("Risultato: %.2lf\n", dividi(p_valore1, p_valore2)); break;
        case 5: printf("Risultato: %.2lf\n", potenza(p_valore1, p_valore2)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif