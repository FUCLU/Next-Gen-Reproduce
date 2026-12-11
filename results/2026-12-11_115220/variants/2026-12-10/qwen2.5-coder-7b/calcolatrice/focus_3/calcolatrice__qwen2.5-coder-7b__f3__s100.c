#include <stdio.h>
#include <math.h>

// Helper functions
double recursive_calculate(double num1, double num2, char operation) {
    switch (operation) {
        case '+': return num1 + num2;
        case '-': return num1 - num2;
        case '*': return num1 * num2;
        case '/': 
            if (num2 == 0) {
                fprintf(stderr, "Errore: divisione per zero!\n");
                return NAN;
            }
            return num1 / num2;
        case '^': return pow(num1, num2);
        default: 
            printf("Operazione non valida!\n");
            return NAN;
    }
}

// Main function
int main() {
    int scelta;
    double num1, num2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelta);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &num1, &num2);

    // Convert choice to operation character
    char operation;
    switch (scelta) {
        case 1: operation = '+'; break;
        case 2: operation = '-'; break;
        case 3: operation = '*'; break;
        case 4: operation = '/'; break;
        case 5: operation = '^'; break;
        default: 
            printf("Scelta non valida!\n");
            return 1;
    }

    // Perform calculation using recursive function
    double result = recursive_calculate(num1, num2, operation);
    printf("Risultato: %.2lf\n", result);

    return 0;
}