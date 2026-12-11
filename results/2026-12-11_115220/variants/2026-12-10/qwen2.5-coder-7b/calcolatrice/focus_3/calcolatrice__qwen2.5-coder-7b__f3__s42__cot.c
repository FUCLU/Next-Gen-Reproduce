/* COMPLETE standalone compilable C99 file here — no placeholders or omitted functions */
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

double recursive_add(double a, double b) {
    if (b == 0) return a;
    return recursive_add(a + 1, b - 1);
}

double recursive_sub(double a, double b) {
    if (b == 0) return a;
    return recursive_sub(a - 1, b - 1);
}

double recursive_mul(double a, double b) {
    if (b == 0) return 0;
    return recursive_mul(a, b - 1) + a;
}

double recursive_div(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    if (a < b) return 0;
    return recursive_div(a - b, b) + 1;
}

double recursive_pow(double base, double esponente) {
    if (esponente == 0) return 1;
    return base * recursive_pow(base, esponente - 1);
}

// Il main viene compilato solo se NON stai facendo i test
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

    switch (scelta) {
        case 1: printf("Risultato: %.2lf\n", recursive_add(num1, num2)); break;
        case 2: printf("Risultato: %.2lf\n", recursive_sub(num1, num2)); break;
        case 3: printf("Risultato: %.2lf\n", recursive_mul(num1, num2)); break;
        case 4: printf("Risultato: %.2lf\n", recursive_div(num1, num2)); break;
        case 5: printf("Risultato: %.2lf\n", recursive_pow(num1, num2)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif