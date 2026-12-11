#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
long fibonacci(long fibNum) {
    if (fibNum <= 1) return fibNum;
    return fibonacci(fibNum - 1) + fibonacci(fibNum - 2);
}

// Kiem tra so nguyen to
long is_prime(long primeCandidate) {
    if (primeCandidate < 2) return 0;
    long divisor = 2;
    while (divisor * divisor <= primeCandidate) {
        if (primeCandidate % divisor == 0) return 0;
        divisor++;
    }
    return 1;
}

// Sap xep bubble sort
void bubble_sort(long sortArray[], long arrayLength) {
    long outerIdx = 0;
    while (outerIdx < arrayLength - 1) {
        long innerIdx = 0;
        while (innerIdx < arrayLength - outerIdx - 1) {
            if (sortArray[innerIdx] > sortArray[innerIdx + 1]) {
                long swapValue = sortArray[innerIdx];
                sortArray[innerIdx] = sortArray[innerIdx + 1];
                sortArray[innerIdx + 1] = swapValue;
            }
            innerIdx++;
        }
        outerIdx++;
    }
}

// Tim so lon nhat trong mang
long find_max(long maxArray[], long maxSize) {
    long currentMax = maxArray[0];
    long scanIdx = 1;
    while (scanIdx < maxSize) {
        if (maxArray[scanIdx] > currentMax) currentMax = maxArray[scanIdx];
        scanIdx++;
    }
    return currentMax;
}

// Dao nguoc chuoi
void reverse_string(char *text) {
    long textLength = (long)strlen(text);
    long leftIdx = 0;
    while (leftIdx < textLength / 2) {
        char swapChar = text[leftIdx];
        text[leftIdx] = text[textLength - 1 - leftIdx];
        text[textLength - 1 - leftIdx] = swapChar;
        leftIdx++;
    }
}

// Tinh giai thua
long factorial(long factNum) {
    if (factNum <= 1) return 1;
    return factNum * factorial(factNum - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %ld\n", fibonacci(10));

    // Test prime check
    long primeCandidates[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long primeIdx = 0;
    while (primeIdx < 6) {
        if (is_prime(primeCandidates[primeIdx])) {
            printf("%ld ", primeCandidates[primeIdx]);
        }
        primeIdx++;
    }
    printf("\n");

    // Test sorting
    long sortableArray[] = {64, 25, 12, 22, 11, 90, 5};
    long sortableSize = 7;
    bubble_sort(sortableArray, sortableSize);
    printf("Sorted array: ");
    long sortIdx = 0;
    while (sortIdx < sortableSize) {
        printf("%ld ", sortableArray[sortIdx]);
        sortIdx++;
    }
    printf("\n");

    // Test max
    printf("Max value: %ld\n", find_max(sortableArray, sortableSize));

    // Test string reverse
    char message[] = "Hello World";
    reverse_string(message);
    printf("Reversed: %s\n", message);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}