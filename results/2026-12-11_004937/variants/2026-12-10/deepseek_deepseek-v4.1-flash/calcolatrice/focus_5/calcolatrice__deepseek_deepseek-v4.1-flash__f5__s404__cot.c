/* calcolatrice.c */
#include <stdio.h>
#include <stdlib.h>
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
    static const char *const righe_menu[] = {
        "=== Calcolatrice ===\n",
        "1. Addizione\n",
        "2. Sottrazione\n",
        "3. Moltiplicazione\n",
        "4. Divisione\n",
        "5. Potenza\n",
        "Scelta: "
    };
    static double (*const operazioni[])(double, double) = {
        somma,
        sottrai,
        moltiplica,
        dividi,
        potenza
    };

    const char *const *cursore = righe_menu;
    const char *const *const fine_menu =
        righe_menu + (sizeof(righe_menu) / sizeof(righe_menu[0]));

    while (cursore < fine_menu) {
        fputs(*cursore, stdout);
        ++cursore;
    }

    int scelta = 0;
    double num1 = 0.0;
    double num2 = 0.0;

    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &num1, &num2);

    if (scelta >= 1 && scelta <= 5) {
        double (*const operazione)(double, double) =
            *(operazioni + (scelta - 1));
        double risultato = operazione(num1, num2);

        const size_t capacita = 1024;
        char *buffer = (char *)malloc(capacita);

        if (buffer != NULL) {
            snprintf(buffer, capacita, "Risultato: %.2lf\n", risultato);
            fputs(buffer, stdout);
            free(buffer);
            buffer = NULL;
        } else {
            printf("Risultato: %.2lf\n", risultato);
        }
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif