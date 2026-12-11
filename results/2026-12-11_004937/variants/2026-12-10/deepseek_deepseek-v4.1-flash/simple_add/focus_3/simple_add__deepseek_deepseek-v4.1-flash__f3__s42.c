#include <stdio.h>

int recursive_add(int base, int delta) {
    if (delta > 0) {
        return recursive_add(base + 1, delta - 1);
    } else if (delta < 0) {
        return recursive_add(base - 1, delta + 1);
    }
    return base;
}

void output_result(int value) {
    printf("Result: %d\n", value);
}

int main(void) {
    int first = 5;
    int second = 7;
    int sum = 0;

    for (int i = 0; i < 1; i++) {
        sum = recursive_add(first, second);
    }

    output_result(sum);
    return 0;
}