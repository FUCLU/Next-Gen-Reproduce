// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double addendoA, double addendoB) {
    return addendoA + addendoB;
}

double sottrai(double minuendo, double sottraendo) {
    return minuendo - sottraendo;
}

double moltiplica(double fattoreA, double fattoreB) {
    return fattoreA * fattoreB;
}

double dividi(double dividendo, double divisore) {
    if (divisore == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return dividendo / divisore;
}

double potenza(double basePotenza, double esponentePotenza) {
    return pow(basePotenza, esponentePotenza);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    long sceltaOperazione;
    double primoNumero, secondoNumero;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%ld", &sceltaOperazione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &primoNumero, &secondoNumero);

    switch (sceltaOperazione) {
        case 1: printf("Risultato: %.2lf\n", somma(primoNumero, secondoNumero)); break;
        case 2: printf("Risultato: %.2lf\n", sottrai(primoNumero, secondoNumero)); break;
        case 3: printf("Risultato: %.2lf\n", moltiplica(primoNumero, secondoNumero)); break;
        case 4: printf("Risultato: %.2lf\n", dividi(primoNumero, secondoNumero)); break;
        case 5: printf("Risultato: %.2lf\n", potenza(primoNumero, secondoNumero)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif