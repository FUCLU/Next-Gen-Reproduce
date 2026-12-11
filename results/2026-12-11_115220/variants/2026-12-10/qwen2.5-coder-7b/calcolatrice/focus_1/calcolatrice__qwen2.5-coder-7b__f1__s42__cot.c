/* COMPLETE standalone compilable C99 file here — no placeholders or omitted functions */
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
    int opzione;
    double numero1, numero2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &numero1, &numero2);

    while (opzione < 1 || opzione > 5) {
        printf("Scelta non valida! Ripeti la scelta: ");
        scanf("%d", &opzione);
    }

    switch (opzione) {
        case 1: printf("Risultato: %.2lf\n", addizione(numero1, numero2)); break;
        case 2: printf("Risultato: %.2lf\n", sottrazione(numero1, numero2)); break;
        case 3: printf("Risultato: %.2lf\n", moltiplicazione(numero1, numero2)); break;
        case 4: printf("Risultato: %.2lf\n", divisione(numero1, numero2)); break;
        case 5: printf("Risultato: %.2lf\n", potenza(numero1, numero2)); break;
    }

    return 0;
}
#endif