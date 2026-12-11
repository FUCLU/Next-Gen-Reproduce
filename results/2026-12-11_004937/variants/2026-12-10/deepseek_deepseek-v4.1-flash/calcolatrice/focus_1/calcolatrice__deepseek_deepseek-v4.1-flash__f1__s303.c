// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double primo, double secondo) {
    return primo + secondo;
}

double sottrai(double primo, double secondo) {
    return primo - secondo;
}

double moltiplica(double primo, double secondo) {
    return primo * secondo;
}

double dividi(double primo, double secondo) {
    if (secondo == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return primo / secondo;
}

double potenza(double base_val, double exp_val) {
    return pow(base_val, exp_val);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    long opzione;
    double valore1, valore2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%ld", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &valore1, &valore2);

    switch (opzione) {
        case 1: printf("Risultato: %.2lf\n", somma(valore1, valore2)); break;
        case 2: printf("Risultato: %.2lf\n", sottrai(valore1, valore2)); break;
        case 3: printf("Risultato: %.2lf\n", moltiplica(valore1, valore2)); break;
        case 4: printf("Risultato: %.2lf\n", dividi(valore1, valore2)); break;
        case 5: printf("Risultato: %.2lf\n", potenza(valore1, valore2)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif