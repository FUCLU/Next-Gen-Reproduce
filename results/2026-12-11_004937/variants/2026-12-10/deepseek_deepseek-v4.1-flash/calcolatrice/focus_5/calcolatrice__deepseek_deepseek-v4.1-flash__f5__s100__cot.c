/* calcolatrice.c */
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

typedef double (*operazione_fn)(double, double);

struct Operazione {
    int codice;
    operazione_fn funzione;
};

static const struct Operazione tabella_operazioni[] = {
    {1, somma},
    {2, sottrai},
    {3, moltiplica},
    {4, dividi},
    {5, potenza}
};

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int scelta_utente;
    double primo_numero, secondo_numero;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelta_utente);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &primo_numero, &secondo_numero);

    const struct Operazione *p = tabella_operazioni;
    const struct Operazione *fine = tabella_operazioni + sizeof(tabella_operazioni) / sizeof(tabella_operazioni[0]);
    int trovato = 0;

    while (p < fine) {
        if (p->codice == scelta_utente) {
            printf("Risultato: %.2lf\n", p->funzione(primo_numero, secondo_numero));
            trovato = 1;
            break;
        }
        ++p;
    }

    if (!trovato) {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif