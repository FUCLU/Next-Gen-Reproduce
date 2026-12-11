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

#ifndef TEST_MODE

static const char *menu_lines[] = {
    "=== Calcolatrice ===\n",
    "1. Addizione\n",
    "2. Sottrazione\n",
    "3. Moltiplicazione\n",
    "4. Divisione\n",
    "5. Potenza\n",
    "Scelta: "
};

static void stampa_menu_ricorsivo(int indice) {
    if (indice >= 7) {
        return;
    }
    printf("%s", menu_lines[indice]);
    stampa_menu_ricorsivo(indice + 1);
}

static void stampa_menu(void) {
    stampa_menu_ricorsivo(0);
}

static int leggi_scelta(void) {
    int scelta;
    scanf("%d", &scelta);
    return scelta;
}

static void leggi_operandi(double *num1, double *num2) {
    printf("Inserisci due numeri: ");
    scanf("%lf %lf", num1, num2);
}

static double esegui_operazione(int scelta, double num1, double num2) {
    switch (scelta) {
        case 1: return somma(num1, num2);
        case 2: return sottrai(num1, num2);
        case 3: return moltiplica(num1, num2);
        case 4: return dividi(num1, num2);
        case 5: return potenza(num1, num2);
        default: return NAN;
    }
}

int main() {
    int scelta;
    double num1, num2;

    stampa_menu();
    scelta = leggi_scelta();
    leggi_operandi(&num1, &num2);

    if (scelta >= 1 && scelta <= 5) {
        double risultato = esegui_operazione(scelta, num1, num2);
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}

#endif