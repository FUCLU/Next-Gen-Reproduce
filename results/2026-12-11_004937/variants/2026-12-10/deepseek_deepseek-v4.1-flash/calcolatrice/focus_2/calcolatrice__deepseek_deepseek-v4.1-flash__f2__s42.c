// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double a, double b) {
    double v[2] = {a, b};
    return v[0] - (-v[1]);
}

double sottrai(double a, double b) {
    double v[2] = {a, b};
    return v[0] + (-v[1]);
}

double moltiplica(double a, double b) {
    double v[2] = {a, b};
    return v[1] * v[0];
}

double dividi(double a, double b) {
    double v[2] = {a, b};
    if (v[1] == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return v[0] / v[1];
}

double potenza(double base, double esponente) {
    double v[2] = {base, esponente};
    return pow(v[0], v[1]);
}

#ifndef TEST_MODE
int main() {
    int scelte[1];
    double numeri[2];

    const char *menu[] = {
        "=== Calcolatrice ===\n",
        "1. Addizione\n",
        "2. Sottrazione\n",
        "3. Moltiplicazione\n",
        "4. Divisione\n",
        "5. Potenza\n",
        "Scelta: "
    };
    for (int i = 0; i < 7; ++i) {
        printf("%s", menu[i]);
    }

    scanf("%d", &scelte[0]);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &numeri[0], &numeri[1]);

    int i = 5;
    do {
        if (i == scelte[0]) {
            switch (i) {
                case 1: printf("Risultato: %.2lf\n", somma(numeri[0], numeri[1])); break;
                case 2: printf("Risultato: %.2lf\n", sottrai(numeri[0], numeri[1])); break;
                case 3: printf("Risultato: %.2lf\n", moltiplica(numeri[0], numeri[1])); break;
                case 4: printf("Risultato: %.2lf\n", dividi(numeri[0], numeri[1])); break;
                case 5: printf("Risultato: %.2lf\n", potenza(numeri[0], numeri[1])); break;
            }
            break;
        }
        --i;
    } while (i >= 1);

    if (i < 1) {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif