/* calcolatrice.c — variante metamorfica (C99)
 * Trasformazione: ricorsione limitata con casi base espliciti
 * e decomposizione del main in funzioni ausiliarie coese.
 */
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

/* Il main viene compilato solo se NON stai facendo i test */
#ifndef TEST_MODE

/* Tabella delle voci del menu, indicizzata per posizione. */
static const char *const VOCI_MENU[5] = {
    "1. Addizione",
    "2. Sottrazione",
    "3. Moltiplicazione",
    "4. Divisione",
    "5. Potenza"
};

/* Tabella delle operazioni, indicizzata per posizione. */
typedef double (*operazione_fn)(double, double);

static const operazione_fn OPERAZIONI[5] = {
    somma, sottrai, moltiplica, dividi, potenza
};

/* Stampa ricorsivamente le voci del menu.
 * Caso base: indice >= 5 (oltre l'ultima voce). */
static void stampa_voci_menu(int indice) {
    if (indice >= 5) {
        return;
    }
    printf("%s\n", VOCI_MENU[indice]);
    stampa_voci_menu(indice + 1);
}

/* Stampa intestazione, voci e prompt della scelta. */
static void stampa_menu(void) {
    printf("=== Calcolatrice ===\n");
    stampa_voci_menu(0);
    printf("Scelta: ");
}

/* Legge la scelta dell'utente. */
static int leggi_scelta(void) {
    int scelta = 0;
    scanf("%d", &scelta);
    return scelta;
}

/* Legge i due operandi. */
static void leggi_operandi(double *a, double *b) {
    printf("Inserisci due numeri: ");
    scanf("%lf %lf", a, b);
}

/* Cerca ricorsivamente l'operazione corrispondente alla scelta.
 * Caso base: indice >= 5 (nessuna corrispondenza). */
static double applica_operazione(int scelta, double a, double b, int indice) {
    if (indice >= 5) {
        return NAN;
    }
    if (indice == scelta - 1) {
        return OPERAZIONI[indice](a, b);
    }
    return applica_operazione(scelta, a, b, indice + 1);
}

/* Esegue la scelta e stampa il risultato (o l'errore). */
static void esegui_operazione(int scelta, double a, double b) {
    if (scelta < 1 || scelta > 5) {
        printf("Scelta non valida!\n");
        return;
    }
    double risultato = applica_operazione(scelta, a, b, 0);
    printf("Risultato: %.2lf\n", risultato);
}

int main() {
    stampa_menu();
    int scelta = leggi_scelta();
    double num1 = 0.0;
    double num2 = 0.0;
    leggi_operandi(&num1, &num2);
    esegui_operazione(scelta, num1, num2);
    return 0;
}
#endif