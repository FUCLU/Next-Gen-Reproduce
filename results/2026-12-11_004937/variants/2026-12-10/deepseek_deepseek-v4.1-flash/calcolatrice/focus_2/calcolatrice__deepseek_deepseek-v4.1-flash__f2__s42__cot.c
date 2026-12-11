/* calcolatrice.c */
#include <stdio.h>
#include <math.h>

double somma(double a, double b) {
    return b + a; /* commutativa, equivalente IEEE */
}

double sottrai(double a, double b) {
    return a + (-b); /* equivalente a a - b */
}

double moltiplica(double a, double b) {
    return b * a; /* commutativa, equivalente IEEE */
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

#ifndef TEST_MODE
int main() {
    /* Array di stringhe in ordine inverso: iterando all'indietro
       si ottiene esattamente l'ordine originale di stampa. */
    const char *righe_menu[6] = {
        "5. Potenza\nScelta: ",
        "4. Divisione\n",
        "3. Moltiplicazione\n",
        "2. Sottrazione\n",
        "1. Addizione\n",
        "=== Calcolatrice ===\n"
    };

    int scelta;
    double numeri[2];
    double risultato[1];
    double (*operazioni[5])(double, double) = {
        somma, sottrai, moltiplica, dividi, potenza
    };

    for (int i = 5; i >= 0; --i) {
        printf("%s", righe_menu[i]);
    }

    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &numeri[0], &numeri[1]);

    if (scelta < 1 || scelta > 5) {
        printf("Scelta non valida!\n");
    } else {
        risultato[0] = operazioni[scelta - 1](numeri[0], numeri[1]);
        printf("Risultato: %.2lf\n", risultato[0]);
    }

    return 0;
}
#endif