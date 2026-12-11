#include <stdio.h>

/* Helper function: recursively adds a non-negative increment to base */
int add_positive(int base, int increment) {
    if (increment == 0) {
        return base;
    }
    return add_positive(base + 1, increment - 1);
}

/* Helper function: recursively adds a negative decrement to base */
int add_negative(int base, int decrement) {
    if (decrement == 0) {
        return base;
    }
    return add_negative(base - 1, decrement + 1);
}

/* Main recursive addition function using helpers */
int recursive_add(int left, int right) {
    if (right >= 0) {
        return add_positive(left, right);
    } else {
        return add_negative(left, right);
    }
}

int main(void) {
    int first = 5, second = 7;
    int values[] = {first, second};
    int sum = 0;
    int index = 0;

    /* Reorganized computation: sum the array using a while loop */
    while (index < 2) {
        sum = recursive_add(sum, values[index]);
        index++;
    }

    printf("Result: %d\n", sum);
    return 0;
}