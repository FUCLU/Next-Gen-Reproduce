#include <stdio.h>
#include <math.h>

double somma(double a, double b) {
    return b + a;
}

double sottrai(double a, double b) {
    return a - b;
}

double moltiplica(double a, double b) {
    return b * a;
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
    double numeri[2];
    double (*operazioni[5])(double, double) = { somma, sottrai, moltiplica, dividi, potenza };
    int scelte[5] = { 1, 2, 3, 4, 5 };
    int trovato = 0;
    int i;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &numeri[0], &numeri[1]);

    for (i = 4; i >= 0; i--) {
        if (scelte[i] == scelta) {
            printf("Risultato: %.2lf\n", operazioni[i](numeri[0], numeri[1]));
            trovato = 1;
            break;
        }
    }

    if (!trovato) {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif