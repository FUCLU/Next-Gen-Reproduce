// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double x, double y) {
    double valori[2] = {x, y};
    double accumulatore = 0.0;
    for (int indice = 1; indice >= 0; --indice) {
        accumulatore += valori[indice];
    }
    return accumulatore;
}

double sottrai(double x, double y) {
    double valori[2] = {x, y};
    double accumulatore = 0.0;
    int indice = 1;
    while (indice >= 0) {
        accumulatore = valori[indice] - accumulatore;
        --indice;
    }
    return accumulatore;
}

double moltiplica(double x, double y) {
    double valori[2] = {x, y};
    double accumulatore = 1.0;
    int indice = 1;
    do {
        accumulatore *= valori[indice];
        --indice;
    } while (indice >= 0);
    return accumulatore;
}

double dividi(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    double valori[2] = {x, y};
    double accumulatore = 1.0;
    for (int indice = 1; indice >= 0; --indice) {
        accumulatore = valori[indice] / accumulatore;
    }
    return accumulatore;
}

double potenza(double base, double esponente) {
    double valori[2] = {base, esponente};
    double b = 0.0, e = 0.0;
    int indice = 1;
    while (indice >= 0) {
        if (indice == 1) e = valori[indice];
        else b = valori[indice];
        --indice;
    }
    return pow(b, e);
}

#ifndef TEST_MODE
int main() {
    const char *voci_menu[] = {
        "5. Potenza\n",
        "4. Divisione\n",
        "3. Moltiplicazione\n",
        "2. Sottrazione\n",
        "1. Addizione\n",
        "=== Calcolatrice ===\n"
    };
    for (int i = 5; i >= 0; --i) {
        printf("%s", voci_menu[i]);
    }
    printf("Scelta: ");

    int opzione;
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    double numeri[2];
    scanf("%lf %lf", &numeri[0], &numeri[1]);

    switch (opzione) {
        case 1: printf("Risultato: %.2lf\n", somma(numeri[0], numeri[1])); break;
        case 2: printf("Risultato: %.2lf\n", sottrai(numeri[0], numeri[1])); break;
        case 3: printf("Risultato: %.2lf\n", moltiplica(numeri[0], numeri[1])); break;
        case 4: printf("Risultato: %.2lf\n", dividi(numeri[0], numeri[1])); break;
        case 5: printf("Risultato: %.2lf\n", potenza(numeri[0], numeri[1])); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif