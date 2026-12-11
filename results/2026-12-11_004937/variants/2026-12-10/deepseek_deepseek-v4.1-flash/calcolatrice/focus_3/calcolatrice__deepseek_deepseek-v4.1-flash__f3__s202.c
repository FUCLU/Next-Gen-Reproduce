// calcolatrice_trasformata.c
#include <stdio.h>
#include <math.h>

/* Helper functions for arithmetic operations */
double addizione(double x, double y) {
    return x + y;
}

double sottrazione(double x, double y) {
    return x - y;
}

double moltiplicazione(double x, double y) {
    return x * y;
}

double divisione(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return x / y;
}

double elevamento(double base, double esponente) {
    return pow(base, esponente);
}

/* Helper function to print the menu using a loop */
void stampa_menu(void) {
    const char *voci[] = {
        "=== Calcolatrice ===\n",
        "1. Addizione\n",
        "2. Sottrazione\n",
        "3. Moltiplicazione\n",
        "4. Divisione\n",
        "5. Potenza\n",
        "Scelta: "
    };
    int numero_voci = sizeof(voci) / sizeof(voci[0]);
    for (int i = 0; i < numero_voci; i++) {
        printf("%s", voci[i]);
    }
}

/* Helper function to read the user's choice */
int leggi_scelta(void) {
    int opzione;
    scanf("%d", &opzione);
    return opzione;
}

/* Helper function to read two operands */
void leggi_operandi(double *primo, double *secondo) {
    scanf("%lf %lf", primo, secondo);
}

/* Recursive function to execute the chosen operation */
double esegui_operazione_ricorsiva(int scelta, double a, double b,
                                   double (*operazioni[])(double, double),
                                   int indice) {
    if (indice == scelta - 1) {
        return operazioni[indice](a, b);
    }
    return esegui_operazione_ricorsiva(scelta, a, b, operazioni, indice + 1);
}

#ifndef TEST_MODE
int main() {
    int opzione;
    double primo_numero, secondo_numero;

    stampa_menu();
    opzione = leggi_scelta();

    printf("Inserisci due numeri: ");
    leggi_operandi(&primo_numero, &secondo_numero);

    /* Array of function pointers for the operations */
    double (*operazioni[])(double, double) = {
        addizione,
        sottrazione,
        moltiplicazione,
        divisione,
        elevamento
    };

    if (opzione >= 1 && opzione <= 5) {
        double risultato = esegui_operazione_ricorsiva(opzione, primo_numero, secondo_numero, operazioni, 0);
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif