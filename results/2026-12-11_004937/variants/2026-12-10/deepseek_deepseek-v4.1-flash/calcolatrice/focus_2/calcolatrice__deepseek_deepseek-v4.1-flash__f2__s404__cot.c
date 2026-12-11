#include <stdio.h>
#include <math.h>

double somma(double a, double b) {
    double v[2] = { a, b };
    return v[1] + v[0];
}

double sottrai(double a, double b) {
    double v[2] = { a, b };
    return v[0] - v[1];
}

double moltiplica(double a, double b) {
    double v[2] = { a, b };
    return v[1] * v[0];
}

double dividi(double a, double b) {
    double v[2] = { a, b };
    if (v[1] == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return v[0] / v[1];
}

double potenza(double base, double esponente) {
    double v[2] = { base, esponente };
    return pow(v[0], v[1]);
}

#ifndef TEST_MODE
int main() {
    int scelta;
    double num1, num2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &num1, &num2);

    double argomenti[2] = { num1, num2 };
    double (*operazioni[5])(double, double) = { somma, sottrai, moltiplica, dividi, potenza };
    double risultati[1] = { 0.0 };
    int trovato = 0;

    for (int i = 4; i >= 0; i--) {
        if (i + 1 == scelta) {
            risultati[0] = operazioni[i](argomenti[0], argomenti[1]);
            trovato = 1;
            break;
        }
    }

    if (trovato) {
        printf("Risultato: %.2lf\n", risultati[0]);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif