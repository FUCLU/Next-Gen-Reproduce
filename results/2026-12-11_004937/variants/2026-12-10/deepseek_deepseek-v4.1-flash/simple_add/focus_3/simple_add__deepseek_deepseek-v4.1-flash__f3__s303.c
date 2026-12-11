#include <stdio.h>

// Helper function: recursive addition
int recursive_add(int base, int increment) {
    if (increment == 0) {
        return base;
    }
    if (increment > 0) {
        return recursive_add(base + 1, increment - 1);
    }
    return recursive_add(base - 1, increment + 1);
}

// Helper function: print an integer using loops
void print_result(int value) {
    char buffer[32];
    int pos = 0;
    int is_negative = 0;

    if (value < 0) {
        is_negative = 1;
        value = -value;
    }

    if (value == 0) {
        buffer[pos++] = '0';
    } else {
        while (value > 0) {
            buffer[pos++] = (value % 10) + '0';
            value /= 10;
        }
    }

    if (is_negative) {
        buffer[pos++] = '-';
    }

    // Reverse the digit buffer
    for (int i = 0, j = pos - 1; i < j; i++, j--) {
        char temp = buffer[i];
        buffer[i] = buffer[j];
        buffer[j] = temp;
    }

    buffer[pos] = '\0';
    printf("Result: %s\n", buffer);
}

int main() {
    int alpha = 5;
    int beta = 7;
    int gamma = recursive_add(alpha, beta);
    print_result(gamma);
    return 0;
}