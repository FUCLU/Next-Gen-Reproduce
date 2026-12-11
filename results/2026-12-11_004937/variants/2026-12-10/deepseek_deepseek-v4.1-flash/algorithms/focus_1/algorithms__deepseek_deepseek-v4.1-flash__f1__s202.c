#include <stdio.h>
#include <string.h>

long fibonacci(long fibNum) {
    if (fibNum <= 1) return fibNum;
    return fibonacci(fibNum - 1) + fibonacci(fibNum - 2);
}

long is_prime(long num) {
    if (num < 2) return 0;
    long divisor = 2;
    while (divisor * divisor <= num) {
        if (num % divisor == 0) return 0;
        divisor++;
    }
    return 1;
}

void bubble_sort(long data[], long count) {
    long outer = 0;
    while (outer < count - 1) {
        long inner = 0;
        while (inner < count - outer - 1) {
            if (data[inner] > data[inner + 1]) {
                long swapVal = data[inner];
                data[inner] = data[inner + 1];
                data[inner + 1] = swapVal;
            }
            inner++;
        }
        outer++;
    }
}

long find_max(long data[], long count) {
    long maxVal = data[0];
    long idx = 1;
    while (idx < count) {
        if (data[idx] > maxVal) maxVal = data[idx];
        idx++;
    }
    return maxVal;
}

void reverse_string(char *text) {
    long length = strlen(text);
    long pos = 0;
    while (pos < length / 2) {
        char ch = text[pos];
        text[pos] = text[length - 1 - pos];
        text[length - 1 - pos] = ch;
        pos++;
    }
}

long factorial(long factNum) {
    if (factNum <= 1) return 1;
    return factNum * factorial(factNum - 1);
}

int main() {
    printf("Fibonacci(10) = %ld\n", fibonacci(10));

    long candidates[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long primeIdx = 0;
    while (primeIdx < 6) {
        if (is_prime(candidates[primeIdx])) {
            printf("%ld ", candidates[primeIdx]);
        }
        primeIdx++;
    }
    printf("\n");

    long values[] = {64, 25, 12, 22, 11, 90, 5};
    long length = 7;
    bubble_sort(values, length);
    printf("Sorted array: ");
    long sortIdx = 0;
    while (sortIdx < length) {
        printf("%ld ", values[sortIdx]);
        sortIdx++;
    }
    printf("\n");

    printf("Max value: %ld\n", find_max(values, length));

    char message[] = "Hello World";
    reverse_string(message);
    printf("Reversed: %s\n", message);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}