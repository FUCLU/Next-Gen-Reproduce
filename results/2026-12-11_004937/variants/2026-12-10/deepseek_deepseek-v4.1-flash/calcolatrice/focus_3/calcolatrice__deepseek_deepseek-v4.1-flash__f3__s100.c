// calcolatrice.c
#include <stdio.h>
#include <math.h>

double addizione(double a, double b) {
    return a + b;
}

double sottrazione(double a, double b) {
    return a - b;
}

double prodotto(double a, double b) {
    return a * b;
}

double quoziente(double a, double b) {
    if (b == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return a / b;
}

double elevamento(double base, double esponente) {
    return pow(base, esponente);
}

// Helper ricorsivo per stampare il menu
void stampa_menu_ricorsivo(int indice) {
    if (indice == 1) {
        printf("1. Addizione\n");
    } else if (indice == 2) {
        printf("2. Sottrazione\n");
    } else if (indice == 3) {
        printf("3. Moltiplicazione\n");
    } else if (indice == 4) {
        printf("4. Divisione\n");
    } else if (indice == 5) {
        printf("5. Potenza\n");
    } else if (indice == 6) {
        printf("Scelta: ");
        return;
    } else {
        return;
    }
    stampa_menu_ricorsivo(indice + 1);
}

// Helper ricorsivo per eseguire l'operazione
double esegui_operazione_ricorsiva(int op, double x, double y, int passo) {
    if (passo == 1) {
        if (op == 1) return addizione(x, y);
        return esegui_operazione_ricorsiva(op, x, y, 2);
    } else if (passo == 2) {
        if (op == 2) return sottrazione(x, y);
        return esegui_operazione_ricorsiva(op, x, y, 3);
    } else if (passo == 3) {
        if (op == 3) return prodotto(x, y);
        return esegui_operazione_ricorsiva(op, x, y, 4);
    } else if (passo == 4) {
        if (op == 4) return quoziente(x, y);
        return esegui_operazione_ricorsiva(op, x, y, 5);
    } else if (passo == 5) {
        if (op == 5) return elevamento(x, y);
        return NAN;
    }
    return NAN;
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    int opzione;
    double valore1, valore2;

    printf("=== Calcolatrice ===\n");
    stampa_menu_ricorsivo(1);

    scanf("%d", &opzione);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &valore1, &valore2);

    if (opzione >= 1 && opzione <= 5) {
        double risultato = esegui_operazione_ricorsiva(opzione, valore1, valore2, 1);
        printf("Risultato: %.2lf\n", risultato);
    } else {
        printf("Scelta non valida!\n");
    }

    return 0;
}
#endif