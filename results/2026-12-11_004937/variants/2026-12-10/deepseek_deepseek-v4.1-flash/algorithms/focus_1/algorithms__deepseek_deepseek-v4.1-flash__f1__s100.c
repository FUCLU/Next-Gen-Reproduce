#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
long fib_calc(long fibIndex) {
    if (fibIndex <= 1) return fibIndex;
    return fib_calc(fibIndex - 1) + fib_calc(fibIndex - 2);
}

// Kiem tra so nguyen to
long prime_check(long candidate) {
    if (candidate < 2) return 0;
    long divisor = 2;
    while (divisor * divisor <= candidate) {
        if (candidate % divisor == 0) return 0;
        divisor++;
    }
    return 1;
}

// Sap xep bubble sort
void bubble_sort_long(long values[], long count) {
    long outer = 0;
    while (outer < count - 1) {
        long inner = 0;
        while (inner < count - outer - 1) {
            if (values[inner] > values[inner + 1]) {
                long swapValue = values[inner];
                values[inner] = values[inner + 1];
                values[inner + 1] = swapValue;
            }
            inner++;
        }
        outer++;
    }
}

// Tim so lon nhat trong mang
long find_max_long(long values[], long count) {
    long maximum = values[0];
    long idx = 1;
    while (idx < count) {
        if (values[idx] > maximum) maximum = values[idx];
        idx++;
    }
    return maximum;
}

// Dao nguoc chuoi
void reverse_text(char *text) {
    long length = strlen(text);
    long pos = 0;
    while (pos < length / 2) {
        char tempChar = text[pos];
        text[pos] = text[length - 1 - pos];
        text[length - 1 - pos] = tempChar;
        pos++;
    }
}

// Tinh giai thua
long factorial_long(long factNum) {
    if (factNum <= 1) return 1;
    return factNum * factorial_long(factNum - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %ld\n", fib_calc(10));

    // Test prime check
    long primeCandidates[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long primeIdx = 0;
    while (primeIdx < 6) {
        if (prime_check(primeCandidates[primeIdx])) {
            printf("%ld ", primeCandidates[primeIdx]);
        }
        primeIdx++;
    }
    printf("\n");

    // Test sorting
    long sortableValues[] = {64, 25, 12, 22, 11, 90, 5};
    long arraySize = 7;
    bubble_sort_long(sortableValues, arraySize);
    printf("Sorted array: ");
    long sortIdx = 0;
    while (sortIdx < arraySize) {
        printf("%ld ", sortableValues[sortIdx]);
        sortIdx++;
    }
    printf("\n");

    // Test max
    printf("Max value: %ld\n", find_max_long(sortableValues, arraySize));

    // Test string reverse
    char textBuffer[] = "Hello World";
    reverse_text(textBuffer);
    printf("Reversed: %s\n", textBuffer);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial_long(6));

    return 0;
}