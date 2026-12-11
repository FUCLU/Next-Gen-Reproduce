// recursive_add.c
#include <stdio.h>

// Helper function to perform addition recursively
int recursive_add(int a, int b) {
    if (b == 0) {
        return a;
    } else {
        return recursive_add(a + 1, b - 1);
    }
}

// Main function to demonstrate the recursive addition
int main() {
    int num1 = 5, num2 = 7;
    int sum = recursive_add(num1, num2);
    printf("Result: %d\n", sum);
    return 0;
}