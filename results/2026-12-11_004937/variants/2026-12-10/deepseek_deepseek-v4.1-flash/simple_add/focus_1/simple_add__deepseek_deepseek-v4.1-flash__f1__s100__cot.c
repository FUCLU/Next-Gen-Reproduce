#include <stdio.h>

long add_values(long first, long second) {
    return first + second;
}

int main() {
    long lhs = 5, rhs = 7;
    long total = add_values(lhs, rhs);
    printf("Result: %ld\n", total);
    return 0;
}