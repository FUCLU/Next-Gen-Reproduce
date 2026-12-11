// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double v[2]) {
    double r = 0.0;
    for (int i = 1; i >= 0; --i) {
        r += v[i];
    }
    return r;
}

double sottrai(double v[2]) {
    double r = 0.0;
    for (int i = 1; i >= 0; --i) {
        if (i == 1) r = v[i];
        else r -= v[i];
    }
    return r;
}

double moltiplica(double v[2]) {
    double r = 1.0;
    for (int i = 1; i >= 0; --i) {
        r *= v[i];
    }
    return r;
}

double dividi(double v[2]) {
    if (v[0] == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    double r = 0.0;
    for (int i = 1; i >= 0; --i) {
        if (i == 1) r = v[i];
        else r /= v[i];
    }
    return r;
}

double potenza(double v[2]) {
    return pow(v[1], v[0]);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int scelte[1];
    double numeri[2];

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelte[0]);

    printf("Inserisci due numeri: ");
    for (int i = 1; i >= 0; --i) {
        scanf("%lf", &numeri[i]);
    }

    do {
        switch (scelte[0]) {
            case 1: printf("Risultato: %.2lf\n", somma(numeri)); break;
            case 2: printf("Risultato: %.2lf\n", sottrai(numeri)); break;
            case 3: printf("Risultato: %.2lf\n", moltiplica(numeri)); break;
            case 4: printf("Risultato: %.2lf\n", dividi(numeri)); break;
            case 5: printf("Risultato: %.2lf\n", potenza(numeri)); break;
            default: printf("Scelta non valida!\n");
        }
    } while (0);

    return 0;
}
#endif