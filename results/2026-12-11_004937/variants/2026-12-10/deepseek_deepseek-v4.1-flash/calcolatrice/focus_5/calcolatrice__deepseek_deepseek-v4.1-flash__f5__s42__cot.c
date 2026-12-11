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
int main() {
    int choice;
    double x, y;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &choice);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &x, &y);

    double (*ops[])(double, double) = { somma, sottrai, moltiplica, dividi, potenza };
    double (*op)(double, double) = NULL;

    if (choice >= 1 && choice <= 5) {
        op = *(ops + (choice - 1));
    }

    if (op != NULL) {
        printf("Risultato: %.2lf\n", op(x, y));
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif