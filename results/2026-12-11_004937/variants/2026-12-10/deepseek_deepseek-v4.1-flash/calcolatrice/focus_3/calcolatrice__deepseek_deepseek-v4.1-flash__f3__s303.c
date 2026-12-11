// calcolatrice_ricorsiva.c
#include <stdio.h>
#include <math.h>

double addizione(double x, double y) {
    return x + y;
}

double sottrazione(double x, double y) {
    return x - y;
}

double prodotto(double x, double y) {
    return x * y;
}

double quoziente(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return x / y;
}

double elevamento(double base, double esponente) {
    return pow(base, esponente);
}

typedef double (*operazione)(double, double);

typedef struct {
    int codice;
    operazione esegui;
} VoceOperazione;

// Funzione ricorsiva per cercare ed eseguire l'operazione
int esegui_ricorsivo(int scelta, double a, double b, VoceOperazione *voci, int indice, int n, double *risultato) {
    if (indice >= n) {
        return 0; // non trovato
    }
    if (voci[indice].codice == scelta) {
        *risultato = voci[indice].esegui(a, b);
        return 1; // trovato
    }
    return esegui_ricorsivo(scelta, a, b, voci, indice + 1, n, risultato);
}

#ifndef TEST_MODE
int main() {
    int opzione;
    double valore1, valore2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &valore1, &valore2);

    VoceOperazione voci[] = {
        {1, addizione},
        {2, sottrazione},
        {3, prodotto},
        {4, quoziente},
        {5, elevamento}
    };
    int n = sizeof(voci) / sizeof(voci[0]);

    double risultato;
    if (esegui_ricorsivo(opzione, valore1, valore2, voci, 0, n, &risultato)) {
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif