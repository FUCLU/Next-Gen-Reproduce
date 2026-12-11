// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double a, double b) {
    return b + a;
}

double sottrai(double a, double b) {
    return a + (-b);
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

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main(void) {
    int scelta;
    double nums[2];

    // Menu lines stored in reverse order to print forward via backward iteration
    const char *menu[] = {
        "4. Divisione\n5. Potenza\nScelta: ",
        "1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n",
        "=== Calcolatrice ===\n"
    };

    for (int i = 2; i >= 0; i--) {
        printf("%s", menu[i]);
    }

    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &nums[0], &nums[1]);

    // Lookup table of function pointers for operations
    double (*ops[5])(double, double) = { somma, sottrai, moltiplica, dividi, potenza };

    if (scelta >= 1 && scelta <= 5) {
        double result = ops[scelta - 1](nums[0], nums[1]);
        printf("Risultato: %.2lf\n", result);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif