// transformed_simple_add.c
#include <stdio.h>

inline int perform_add(int a, int b) {
    return a + b;
}

int main() {
    int num1 = 5, num2 = 7;
    int outcome = perform_add(num1, num2);
    printf("Outcome: %d\n", outcome);
    return 0;
}