/* calcolatrice.c — semantics-preserving C99 variant
 * Focus: array subscripting -> pointer arithmetic, pointer-based traversal,
 * dispatch table walked with a moving pointer instead of indexing.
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
int main(void) {
    /* Menu lines kept as an immutable string table, emitted by walking a pointer. */
    static const char *const messaggi[] = {
        "=== Calcolatrice ===\n",
        "1. Addizione\n",
        "2. Sottrazione\n",
        "3. Moltiplicazione\n",
        "4. Divisione\n",
        "5. Potenza\n",
        "Scelta: "
    };

    /* Operation dispatch table: same five functions, same order as the switch cases. */
    static double (*const operazioni[])(double, double) = {
        somma, sottrai, moltiplica, dividi, potenza
    };

    const char *const *msg = messaggi;
    const char *const *msg_end = messaggi + (sizeof messaggi / sizeof messaggi[0]);

    while (msg < msg_end) {
        fputs(*msg, stdout);
        ++msg;
    }

    int scelta = 0;
    scanf("%d", &scelta);

    fputs("Inserisci due numeri: ", stdout);

    /* Operand buffer traversed with pointer arithmetic (no subscripting). */
    double numeri[2] = { 0.0, 0.0 };
    double *num = numeri;
    scanf("%lf %lf", num, num + 1);

    if (scelta >= 1 && scelta <= 5) {
        double (*const *op) = operazioni;
        op += (scelta - 1);
        printf("Risultato: %.2lf\n", (*op)(*num, *(num + 1)));
    } else {
        fputs("Scelta non valida!\n", stdout);
    }

    return 0;
}
#endif