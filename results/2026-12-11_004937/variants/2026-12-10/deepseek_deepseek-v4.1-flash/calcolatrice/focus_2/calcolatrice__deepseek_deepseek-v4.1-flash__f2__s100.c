// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double x, double y) {
    double v[2] = {x, y};
    // Matematica alternativa: x - (-y) equivale a x + y
    return v[0] - (-v[1]);
}

double sottrai(double x, double y) {
    double v[2] = {x, y};
    // Matematica alternativa: x + (-y) equivale a x - y
    return v[0] + (-v[1]);
}

double moltiplica(double x, double y) {
    double v[2] = {x, y};
    // Matematica alternativa: fma con -0.0 preserva prodotto e zero con segno
    return fma(v[0], v[1], -0.0);
}

double dividi(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    double v[2] = {x, y};
    return v[0] / v[1];
}

double potenza(double base, double esponente) {
    double v[2] = {base, esponente};
    if (v[0] <= 0.0) {
        // Per base non positiva, mantiene il comportamento originale di pow
        return pow(v[0], v[1]);
    }
    // Matematica alternativa per base positiva
    return exp(v[1] * log(v[0]));
}

#ifndef TEST_MODE
int main() {
    int opzione[1];
    double valori[2];
    double esito = 0.0;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &opzione[0]);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &valori[0], &valori[1]);

    // Iterazione inversa con ciclo while
    int i = 5;
    while (i >= 1) {
        if (opzione[0] == i) {
            switch (i) {
                case 1: esito = somma(valori[0], valori[1]); break;
                case 2: esito = sottrai(valori[0], valori[1]); break;
                case 3: esito = moltiplica(valori[0], valori[1]); break;
                case 4: esito = dividi(valori[0], valori[1]); break;
                case 5: esito = potenza(valori[0], valori[1]); break;
            }
            break;
        }
        --i;
    }

    if (opzione[0] >= 1 && opzione[0] <= 5) {
        printf("Risultato: %.2lf\n", esito);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif