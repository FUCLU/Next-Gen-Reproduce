#include <stdio.h>

// Helper function: recursive addition
int add_recursive(int base, int increment) {
    if (increment == 0) {
        return base;
    }
    return add_recursive(base + 1, increment - 1);
}

// Helper function: print result
void print_result(int value) {
    printf("Result: %d\n", value);
}

int main() {
    int num1 = 5, num2 = 7;
    int sum = add_recursive(num1, num2);
    print_result(sum);
    return 0;
}