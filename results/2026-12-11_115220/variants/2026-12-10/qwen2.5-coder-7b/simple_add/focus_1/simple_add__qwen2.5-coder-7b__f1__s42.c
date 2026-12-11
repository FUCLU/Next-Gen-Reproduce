#include <stdio.h>

long sum(long num1, long num2) {
    return num1 + num2;
}

int main() {
    long a = 5, b = 7;
    long output = sum(a, b);
    printf("Output: %ld\n", output);
    return 0;
}