#include <stdio.h>
#include <math.h>

double op_add(double a, double b) {
    return a - (-b);
}

double op_sub(double a, double b) {
    return a + (-b);
}

double op_mul(double a, double b) {
    return a * b;
}

double op_div(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return a / b;
}

double op_pow(double a, double b) {
    return pow(a, b);
}

#ifndef TEST_MODE
int main(void) {
    int scelte[1];
    double valori[2];
    double (*operazioni[6])(double, double) = { NULL, op_add, op_sub, op_mul, op_div, op_pow };

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelte[0]);

    printf("Inserisci due numeri: ");
    int idx = 1;
    while (idx >= 0) {
        scanf("%lf", &valori[idx]);
        --idx;
    }

    if (scelte[0] >= 1 && scelte[0] <= 5) {
        double risultato = operazioni[scelte[0]](valori[1], valori[0]);
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif