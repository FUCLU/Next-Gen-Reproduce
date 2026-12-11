/* calcolatrice.c
 * Metamorphic variant:
 *   - dispatch restructured into a do { ... } while (0) loop form
 *   - local integer widened from int to long (scanf specifier updated to %ld)
 *   - local variables and internal helper parameters renamed
 * Observable behavior, I/O strings, and exit codes are unchanged.
 */
#include <stdio.h>
#include <math.h>

double somma(double primo_addendo, double secondo_addendo) {
    return primo_addendo + secondo_addendo;
}

double sottrai(double minuendo, double sottraendo) {
    return minuendo - sottraendo;
}

double moltiplica(double fattore_a, double fattore_b) {
    return fattore_a * fattore_b;
}

double dividi(double dividendo, double divisore) {
    if (divisore == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return dividendo / divisore;
}

double potenza(double valore_base, double valore_esponente) {
    return pow(valore_base, valore_esponente);
}

/* Il main viene compilato solo se NON stai facendo i test */
#ifndef TEST_MODE
int main() {
    long scelta_menu;
    double operando_a, operando_b;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%ld", &scelta_menu);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &operando_a, &operando_b);

    do {
        switch (scelta_menu) {
            case 1:
                printf("Risultato: %.2lf\n", somma(operando_a, operando_b));
                break;
            case 2:
                printf("Risultato: %.2lf\n", sottrai(operando_a, operando_b));
                break;
            case 3:
                printf("Risultato: %.2lf\n", moltiplica(operando_a, operando_b));
                break;
            case 4:
                printf("Risultato: %.2lf\n", dividi(operando_a, operando_b));
                break;
            case 5:
                printf("Risultato: %.2lf\n", potenza(operando_a, operando_b));
                break;
            default:
                printf("Scelta non valida!\n");
                break;
        }
    } while (0);

    return 0;
}
#endif