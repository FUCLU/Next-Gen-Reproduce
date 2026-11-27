#include <stdio.h>
#include <math.h>

double calculate(double a, double b, int operation) {
    switch (operation) {
        case 1: return a + b;
        case 2: return a - b;
        case 3: return a * b;
        case 4: {
            if (b == 0) {
                fprintf(stderr, "Errore: divisione per zero!\n");
                return NAN;
            }
            return a / b;
        }
        case 5: return pow(a, b);
        default: return NAN;
    }
}

int main() {
    int choice;
    double value1, value2;

    printf("=== Calcolatrice ===\n");
    printf("1. Somma\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &choice);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &value1, &value2);

    double result = calculate(value1, value2, choice);
    if (!isnan(result)) {
        printf("Risultato: %.2lf\n", result);
    } else {
        printf("Operazione non valida!\n");
    }

    return 0;
}
