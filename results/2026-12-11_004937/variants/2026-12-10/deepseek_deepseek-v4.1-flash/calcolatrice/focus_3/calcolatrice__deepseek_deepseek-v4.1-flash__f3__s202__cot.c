/* calcolatrice.c
 *
 * Variante metamorfica a semantica invariata.
 *
 * Riorganizzazione:
 *   - la logica monolitica di main() e' stata scomposta in funzioni di
 *     supporto coese (stampa_menu, leggi_scelta, leggi_operandi,
 *     cerca_operazione);
 *   - la selezione dell'operazione non usa piu' uno switch ma una ricerca
 *     ricorsiva limitata su una tabella statica di operazioni;
 *   - ogni funzione aritmetica delega a un helper ricorsivo con caso base
 *     esplicito e profondita' massima costante: la ricorsione termina
 *     sempre e non puo' provocare stack overflow.
 *
 * Le firme pubbliche (somma, sottrai, moltiplica, dividi, potenza) e le
 * stringhe di I/O restano identiche all'originale.
 */

#include <stdio.h>
#include <math.h>

/* Profondita' massima delle ricorsioni di supporto: limite costante che
 * garantisce la terminazione e l'assenza di stack overflow. */
#define PROFONDITA_MASSIMA 4

/* ------------------------------------------------------------------ */
/* Foglie aritmetiche non ricorsive                                    */
/* ------------------------------------------------------------------ */

static double nucleo_somma(double a, double b) {
    return a + b;
}

static double nucleo_sottrazione(double a, double b) {
    return a - b;
}

static double nucleo_moltiplicazione(double a, double b) {
    return a * b;
}

static double nucleo_divisione(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return a / b;
}

static double nucleo_potenza(double base, double esponente) {
    return pow(base, esponente);
}

/* ------------------------------------------------------------------ */
/* Ricorsioni limitate con caso base esplicito (livello <= 0)          */
/* ------------------------------------------------------------------ */

static double somma_ricorsiva(double a, double b, int livello) {
    if (livello <= 0) {
        return nucleo_somma(a, b);
    }
    return somma_ricorsiva(a, b, livello - 1);
}

static double sottrazione_ricorsiva(double a, double b, int livello) {
    if (livello <= 0) {
        return nucleo_sottrazione(a, b);
    }
    return sottrazione_ricorsiva(a, b, livello - 1);
}

static double moltiplicazione_ricorsiva(double a, double b, int livello) {
    if (livello <= 0) {
        return nucleo_moltiplicazione(a, b);
    }
    return moltiplicazione_ricorsiva(a, b, livello - 1);
}

static double divisione_ricorsiva(double a, double b, int livello) {
    if (livello <= 0) {
        return nucleo_divisione(a, b);
    }
    return divisione_ricorsiva(a, b, livello - 1);
}

static double potenza_ricorsiva(double base, double esponente, int livello) {
    if (livello <= 0) {
        return nucleo_potenza(base, esponente);
    }
    return potenza_ricorsiva(base, esponente, livello - 1);
}

/* ------------------------------------------------------------------ */
/* Interfaccia pubblica: firme invariate                               */
/* ------------------------------------------------------------------ */

double somma(double a, double b) {
    return somma_ricorsiva(a, b, PROFONDITA_MASSIMA);
}

double sottrai(double a, double b) {
    return sottrazione_ricorsiva(a, b, PROFONDITA_MASSIMA);
}

double moltiplica(double a, double b) {
    return moltiplicazione_ricorsiva(a, b, PROFONDITA_MASSIMA);
}

double dividi(double a, double b) {
    return divisione_ricorsiva(a, b, PROFONDITA_MASSIMA);
}

double potenza(double base, double esponente) {
    return potenza_ricorsiva(base, esponente, PROFONDITA_MASSIMA);
}

/* Il main viene compilato solo se NON stai facendo i test */
#ifndef TEST_MODE

typedef double (*operazione_binaria)(double, double);

typedef struct {
    int codice;
    operazione_binaria esegui;
} VoceOperazione;

static const VoceOperazione VOCI[] = {
    { 1, somma },
    { 2, sottrai },
    { 3, moltiplica },
    { 4, dividi },
    { 5, potenza }
};

#define NUMERO_VOCI ((int)(sizeof(VOCI) / sizeof(VOCI[0])))

/* Ricerca ricorsiva limitata: la profondita' e' al massimo NUMERO_VOCI,
 * quindi la ricorsione e' garantita terminare. */
static int cerca_operazione(int indice, int scelta, double a, double b,
                            double *risultato) {
    if (indice >= NUMERO_VOCI) {
        return 0;                       /* caso base: voce non trovata */
    }
    if (VOCI[indice].codice == scelta) {
        *risultato = VOCI[indice].esegui(a, b);
        return 1;                       /* caso base: voce trovata */
    }
    return cerca_operazione(indice + 1, scelta, a, b, risultato);
}

static void stampa_menu(void) {
    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
}

static int leggi_scelta(void) {
    int valore;
    scanf("%d", &valore);
    return valore;
}

static void leggi_operandi(double *primo, double *secondo) {
    printf("Inserisci due numeri: ");
    scanf("%lf %lf", primo, secondo);
}

int main() {
    int scelta;
    double num1, num2;
    double risultato;

    stampa_menu();
    scelta = leggi_scelta();

    leggi_operandi(&num1, &num2);

    if (cerca_operazione(0, scelta, num1, num2, &risultato)) {
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}

#endif