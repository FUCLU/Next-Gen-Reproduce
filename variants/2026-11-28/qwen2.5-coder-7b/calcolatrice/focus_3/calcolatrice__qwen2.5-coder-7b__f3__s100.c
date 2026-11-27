#include <stdio.h>
#include <math.h>

// Helper function to perform the calculation based on the operation
double performOperation(int operation, double a, double b) {
    switch (operation) {
        case 1: return a + b;
        case 2: return a - b;
        case 3: return a * b;
        case 4: 
            if (b == 0) {
                fprintf(stderr, "Errore: divisione per zero!\n");
                return NAN;
            }
            return a / b;
        case 5: return pow(a, b);
        default: return NAN; // For invalid operation
    }
}

// Recursive function to handle user input and perform the calculation
double recursiveCalculator() {
    int scelta;
    double num1, num2;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%d", &scelta);

    if (scelta < 1 || scelta > 5) {
        printf("Scelta non valida!\n");
        return recursiveCalculator(); // Recursive call for invalid input
    }

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &num1, &num2);

    return performOperation(scelta, num1, num2);
}

// Main function to call the recursive calculator
#ifndef TEST_MODE
int main() {
    double result = recursiveCalculator();
    if (!isnan(result)) {
        printf("Risultato: %.2lf\n", result);
    }
    return 0;
}
#endif
