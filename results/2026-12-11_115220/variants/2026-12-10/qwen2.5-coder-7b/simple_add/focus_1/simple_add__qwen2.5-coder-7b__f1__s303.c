// transformed_add.c
#include <stdio.h>

long sum(long a, long b) {
    return a + b;
}

int main() {
    long num1 = 5, num2 = 7;
    long output = sum(num1, num2);
    printf("Output: %ld\n", output);
    return 0;
}