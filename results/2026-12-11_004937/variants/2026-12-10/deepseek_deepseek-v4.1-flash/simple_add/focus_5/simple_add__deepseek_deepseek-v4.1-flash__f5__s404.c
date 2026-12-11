#include <stdio.h>
#include <stdlib.h>

int add(const int *left, const int *right) {
    int total = *left;
    if (*right >= 0) {
        for (int i = 0; i < *right; ++i) {
            ++total;
        }
    } else {
        for (int i = 0; i > *right; --i) {
            --total;
        }
    }
    return total;
}

int main(void) {
    int *pA = malloc(sizeof *pA);
    int *pB = malloc(sizeof *pB);
    int *pSum = malloc(sizeof *pSum);
    if (pA == NULL || pB == NULL || pSum == NULL) {
        free(pA);
        free(pB);
        free(pSum);
        return 1;
    }

    *pA = 5;
    *pB = 7;
    *pSum = add(pA, pB);

    printf("Result: %d\n", *pSum);

    free(pA);
    free(pB);
    free(pSum);
    return 0;
}