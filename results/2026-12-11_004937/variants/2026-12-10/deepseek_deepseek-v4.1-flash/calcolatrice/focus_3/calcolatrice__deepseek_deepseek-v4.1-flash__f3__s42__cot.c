/* calcolatrice.c
 *
 * Variante metamorfica semantics-preserving.
 *
 * La logica monolitica di main() e' stata decomposta in funzioni di
 * supporto coese; il dispatch dell'operazione e la stampa del menu
 * usano ricorsione limitata con caso base esplicito, cosi' la
 * profondita' di ricorsione e' sempre limitata dalla dimensione
 * (costante, nota a compile time) delle tabelle statiche.
 *
 * Comportamento osservabile (stdout/stderr/exit code) invariato.
 */

#include <stdio.h>
#include <math.h>

/* ------------------------------------------------------------------ */
/* Operazioni aritmetiche: firme invariate                             */
/* ------------------------------------------------------------------ */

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

/* ------------------------------------------------------------------ */
/* Tabelle statiche: voci di menu e puntatori alle operazioni          */
/* ------------------------------------------------------------------ */

typedef double (*operazione_fn)(double, double);

static const char *const VOCI_MENU[] = {
    "1. Addizione",
    "2. Sottrazione",
    "3. Moltiplicazione",
    "4. Divisione",
    "5. Potenza"
};

static const operazione_fn OPERAZIONI[] = {
    somma,
    sottrai,
    moltiplica,
    dividi,
    potenza
};

#define NUMERO_VOCI       ((int)(sizeof(VOCI_MENU) / sizeof(VOCI_MENU[0])))
#define NUMERO_OPERAZIONI ((int)(sizeof(OPERAZIONI) / sizeof(OPERAZIONI[0])))

/* ------------------------------------------------------------------ */
/* Stampa ricorsiva delle voci di menu.                                */
/* Caso base: indice >= totale  ->  nessuna voce rimasta.              */
/* Profondita' massima = NUMERO_VOCI + 1.                              */
/* ------------------------------------------------------------------ */

static void stampa_voci_ricorsiva(const char *const *voci,
                                  int indice,
                                  int totale)
{
    if (indice >= totale) {
        return;                 /* caso base esplicito */
    }
    printf("%s\n", voci[indice]);
    stampa_voci_ricorsiva(voci, indice + 1, totale);
}

static void stampa_intestazione_menu(void)
{
    printf("=== Calcolatrice ===\n");
    stampa_voci_ricorsiva(VOCI_MENU, 0, NUMERO_VOCI);
    printf("Scelta: ");
}

/* ------------------------------------------------------------------ */
/* Lettura degli operandi                                              */
/* ------------------------------------------------------------------ */

static void leggi_operandi(double *primo, double *secondo)
{
    printf("Inserisci due numeri: ");
    scanf("%lf %lf", primo, secondo);
}

/* ------------------------------------------------------------------ */
/* Dispatch ricorsivo dell'operazione scelta.                          */
/* Ritorna 1 se la scelta e' valida, 0 altrimenti.                     */
/* Caso base: indice >= totale  ->  scelta non trovata.                */
/* Profondita' massima = NUMERO_OPERAZIONI + 1.                        */
/* ------------------------------------------------------------------ */

static int esegui_operazione_ricorsiva(const operazione_fn *ops,
                                       int indice,
                                       int totale,
                                       int scelta,
                                       double a,
                                       double b)
{
    if (indice >= totale) {
        return 0;               /* caso base esplicito */
    }
    if (indice + 1 == scelta) {
        printf("Risultato: %.2lf\n", ops[indice](a, b));
        return 1;
    }
    return esegui_operazione_ricorsiva(ops, indice + 1, totale,
                                       scelta, a, b);
}

/* ------------------------------------------------------------------ */
/* main: solo orchestrazione                                           */
/* ------------------------------------------------------------------ */

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int scelta;
    double num1, num2;

    stampa_intestazione_menu();
    scanf("%d", &scelta);

    leggi_operandi(&num1, &num2);

    if (!esegui_operazione_ricorsiva(OPERAZIONI, 0, NUMERO_OPERAZIONI,
                                     scelta, num1, num2)) {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif