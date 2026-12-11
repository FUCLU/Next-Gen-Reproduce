#include <stdio.h>
#include <math.h>

double addizione(double a, double b) {
    return a + b;
}

double sottrazione(double a, double b) {
    return a - b;
}

double moltiplicazione(double a, double b) {
    return a * b;
}

double divisione(double a, double b) {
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
    long int decisione;
    long double numero1, numero2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%ld", &decisione);

    printf("Inserisci due numeri: ");
    scanf("%Lf %Lf", &numero1, &numero2);

    while (decisione < 1 || decisione > 5) {
        printf("Scelta non valida! Inserisci di nuovo: ");
        scanf("%ld", &decisione);
    }

    switch (decisione) {
        case 1: printf("Risultato: %.2Lf\n", addizione(numero1, numero2)); break;
        case 2: printf("Risultato: %.2Lf\n", sottrazione(numero1, numero2)); break;
        case 3: printf("Risultato: %.2Lf\n", moltiplicazione(numero1, numero2)); break;
        case 4: printf("Risultato: %.2Lf\n", divisione(numero1, numero2)); break;
        case 5: printf("Risultato: %.2Lf\n", potenza(numero1, numero2)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif