// calcolatrice.c
#include <stdio.h>
#include <math.h>

double addizione(double x, double y) {
    return x + y;
}

double sottrazione(double x, double y) {
    return x - y;
}

double moltiplicazione(double x, double y) {
    return x * y;
}

double divisione(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return x / y;
}

double elevamento(double base, double esponente) {
    return pow(base, esponente);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int opzione;
    double valore1, valore2;
    int *pOpzione = &opzione;
    double *pValore1 = &valore1;
    double *pValore2 = &valore2;

    const char *righe_menu[] = {
        "=== Calcolatrice ===\n",
        "1. Addizione\n",
        "2. Sottrazione\n",
        "3. Moltiplicazione\n",
        "4. Divisione\n",
        "5. Potenza\n",
        "Scelta: "
    };

    for (const char **pRiga = righe_menu; pRiga < righe_menu + 7; ++pRiga) {
        printf("%s", *pRiga);
    }

    scanf("%d", pOpzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", pValore1, pValore2);

    double (*operazioni[])(double, double) = {
        addizione,
        sottrazione,
        moltiplicazione,
        divisione,
        elevamento
    };

    double (*operazione)(double, double) = NULL;
    if (*pOpzione >= 1 && *pOpzione <= 5) {
        operazione = *(operazioni + (*pOpzione - 1));
    }

    if (operazione != NULL) {
        double risultato = operazione(*pValore1, *pValore2);
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif