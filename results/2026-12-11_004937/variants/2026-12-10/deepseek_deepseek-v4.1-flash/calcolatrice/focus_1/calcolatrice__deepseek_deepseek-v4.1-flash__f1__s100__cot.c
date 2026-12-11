// calcolatrice.c
#include <stdio.h>
#include <math.h>

double somma(double left_operand, double right_operand) {
    return left_operand + right_operand;
}

double sottrai(double left_operand, double right_operand) {
    return left_operand - right_operand;
}

double moltiplica(double left_operand, double right_operand) {
    return left_operand * right_operand;
}

double dividi(double left_operand, double right_operand) {
    if (right_operand == 0) {
        fprintf(stderr, "Errore: divisione per zero!\n");
        return NAN;
    }
    return left_operand / right_operand;
}

double potenza(double base_value, double exponent_value) {
    return pow(base_value, exponent_value);
}

// Il main viene compilato solo se NON stai facendo i test
#ifndef TEST_MODE
int main() {
    long menu_choice_value;
    double first_number_value, second_number_value;

    printf("=== Calcolatrice ===\n");
    printf("1. Addizione\n2. Sottrazione\n3. Moltiplicazione\n");
    printf("4. Divisione\n5. Potenza\nScelta: ");
    scanf("%ld", &menu_choice_value);

    printf("Inserisci due numeri: ");
    scanf("%lf %lf", &first_number_value, &second_number_value);

    switch (menu_choice_value) {
        case 1: printf("Risultato: %.2lf\n", somma(first_number_value, second_number_value)); break;
        case 2: printf("Risultato: %.2lf\n", sottrai(first_number_value, second_number_value)); break;
        case 3: printf("Risultato: %.2lf\n", moltiplica(first_number_value, second_number_value)); break;
        case 4: printf("Risultato: %.2lf\n", dividi(first_number_value, second_number_value)); break;
        case 5: printf("Risultato: %.2lf\n", potenza(first_number_value, second_number_value)); break;
        default: printf("Scelta non valida!\n");
    }

    return 0;
}
#endif