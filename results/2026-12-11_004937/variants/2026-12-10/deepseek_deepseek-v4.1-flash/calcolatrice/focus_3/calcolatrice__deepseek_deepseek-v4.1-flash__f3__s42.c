// calcolatrice_ricorsiva.c
#include <stdio.h>
#include <math.h>

typedef double (*OperazioneBinaria)(double, double);

typedef struct {
    int codice;
    OperazioneBinaria esegui;
} VoceOperazione;

static double addizione(double x, double y) {
    return x + y;
}

static double sottrazione(double x, double y) {
    return x - y;
}

static double moltiplicazione(double x, double y) {
    return x * y;
}

static double divisione(double x, double y) {
    if (y == 0.0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return x / y;
}

static double elevamento(double base, double esponente) {
    return pow(base, esponente);
}

static const VoceOperazione tabella_operazioni[] = {
    {1, addizione},
    {2, sottrazione},
    {3, moltiplicazione},
    {4, divisione},
    {5, elevamento}
};

static int cerca_ed_esegui(const VoceOperazione *voci, int rimanenti,
                           int codice, double a, double b, double *risultato) {
    if (rimanenti <= 0) {
        return 0;
    }
    if (voci->codice == codice) {
        *risultato = voci->esegui(a, b);
        return 1;
    }
    return cerca_ed_esegui(voci + 1, rimanenti - 1, codice, a, b, risultato);
}

#ifndef TEST_MODE
int main(void) {
    int opzione;
    double primo_valore, secondo_valore;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &primo_valore, &secondo_valore);

    double risultato;
    if (cerca_ed_esegui(tabella_operazioni,
                        (int)(sizeof(tabella_operazioni) / sizeof(tabella_operazioni[0])),
                        opzione, primo_valore, secondo_valore, &risultato)) {
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif