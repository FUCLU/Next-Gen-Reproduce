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

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int choice;
    double operand1, operand2;

    printf("=== Calcolatrice ===\n");
    printf("1. Aggiunta\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &choice);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &operand1, &operand2);

    double (*operations[5])(double, double) = {somma, sottrai, moltiplica, dividi, potenza};
    if (choice >= 1 && choice <= 5) {
        printf("Risultato: %.2lf\n", operations[choice - 1](operand1, operand2));
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif