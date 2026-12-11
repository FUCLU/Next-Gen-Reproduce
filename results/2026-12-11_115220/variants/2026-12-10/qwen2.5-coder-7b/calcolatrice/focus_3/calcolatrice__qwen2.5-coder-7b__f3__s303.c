#include <stdio.h>
#include <math.h>
#include <stdlib.h>

// Helper functions
double recursive_calculate(double a, double b, int operation);
void print_menu();
int get_choice();
double get_numbers(double *num1, double *num2);

// Recursive calculation function
double recursive_calculate(double a, double b, int operation) {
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
        default: 
            fprintf(stderr, "Scelta non valida!\n");
            return NAN;
    }
}

// Print the menu
void print_menu() {
    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
}

// Get user choice
int get_choice() {
    int choice;
    scanf("%d", &choice);
    return choice;
}

// Get numbers from user
double get_numbers(double *num1, double *num2) {
    printf("Inserisci due numeri: ");
    scanf("%lf %lf", num1, num2);
    return 0; // Return value not used, just for function signature compatibility
}

// Main function
#ifndef TEST_MODE
int main() {
    int choice;
    double num1, num2;

    print_menu();
    choice = get_choice();
    get_numbers(&num1, &num2);

    double result = recursive_calculate(num1, num2, choice);
    printf("Risultato: %.2lf\n", result);

    return 0;
}
#endif