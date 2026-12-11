// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double a, double b) {
    return a - (-b);
}

double sottrai(double a, double b) {
    return a + (-b);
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

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int opzione;
    double x, y;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &x, &y);

    double (*operazioni[5])(double, double) = {
        somma, sottrai, moltiplica, dividi, potenza
    };

    double risultato = 0.0;
    int trovato = 0;

    for (int i = 4; i >= 0; i--) {
        if (i + 1 == opzione) {
            risultato = operazioni[i](x, y);
            trovato = 1;
            break;
        }
    }

    if (trovato) {
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif