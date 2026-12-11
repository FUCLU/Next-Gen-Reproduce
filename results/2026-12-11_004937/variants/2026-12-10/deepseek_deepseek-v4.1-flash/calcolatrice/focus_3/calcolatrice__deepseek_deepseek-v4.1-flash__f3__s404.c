// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double x, double y) {
    return x + y;
}

double sottrai(double x, double y) {
    return x - y;
}

double moltiplica(double x, double y) {
    return x * y;
}

double dividi(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return x / y;
}

double potenza(double b, double e) {
    return pow(b, e);
}

// Helper typedef and recursive dispatch function
typedef double (*operazione)(double, double);

double esegui_ricorsivo(int scelta, double valore1, double valore2, operazione funzioni[], int indice) {
    if (indice == scelta - 1) {
        return funzioni[indice](valore1, valore2);
    }
    return esegui_ricorsivo(scelta, valore1, valore2, funzioni, indice + 1);
}

#ifndef TEST_MODE
int main() {
    int opzione;
    double valore1, valore2;

    printf("=== Calcolatrice ===\n");

    const char *voci[] = {
        "1. Addizione",
        "2. Sottrazione",
        "3. Moltiplicazione",
        "4. Divisione",
        "5. Potenza"
    };
    for (int i = 0; i < 5; i++) {
        printf("%s\n", voci[i]);
    }
    printf("Scelta: ");
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &valore1, &valore2);

    if (opzione < 1 || opzione > 5) {
        printf("Scelta non valida!\n");
    } else {
        operazione funzioni[] = { somma, sottrai, moltiplica, dividi, potenza };
        double risultato = esegui_ricorsivo(opzione, valore1, valore2, funzioni, 0);
        printf("Risultato: %.2lf\n", risultato);
    }

    return 0;
}
#endif