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

static void stampa_opzioni(const char *opzioni[], int indice, int totale) {
    if (indice >= totale) {
        return;
    }
    printf("%s\n", opzioni[indice]);
    stampa_opzioni(opzioni, indice + 1, totale);
}

static void stampa_menu(void) {
    const char *opzioni[] = {
        "1. Addizione",
        "2. Sottrazione",
        "3. Moltiplicazione",
        "4. Divisione",
        "5. Potenza"
    };
    printf("=== Calcolatrice ===\n");
    stampa_opzioni(opzioni, 0, 5);
    printf("Scelta: ");
}

static int leggi_scelta(void) {
    int scelta;
    scanf("%d", &scelta);
    return scelta;
}

static void leggi_numeri(double *num1, double *num2) {
    printf("Inserisci due numeri: ");
    scanf("%lf %lf", num1, num2);
}

static void esegui_calcolo(int scelta, double num1, double num2) {
    switch (scelta) {
        case 1:
            printf("Risultato: %.2lf\n", somma(num1, num2));
            break;
        case 2:
            printf("Risultato: %.2lf\n", sottrai(num1, num2));
            break;
        case 3:
            printf("Risultato: %.2lf\n", moltiplica(num1, num2));
            break;
        case 4:
            printf("Risultato: %.2lf\n", dividi(num1, num2));
            break;
        case 5:
            printf("Risultato: %.2lf\n", potenza(num1, num2));
            break;
        default:
            printf("Scelta non valida!\n");
    }
}

#ifndef TEST_MODE
int main() {
    int scelta;
    double num1, num2;

    stampa_menu();
    scelta = leggi_scelta();
    leggi_numeri(&num1, &num2);
    esegui_calcolo(scelta, num1, num2);

    return 0;
}
#endif