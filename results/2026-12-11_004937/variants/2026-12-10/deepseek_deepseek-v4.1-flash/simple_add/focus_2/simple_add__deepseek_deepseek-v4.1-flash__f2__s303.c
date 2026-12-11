#include <stdio.h>

int sumArray(int arr[], int size) {
    int total = 0;
    int idx = size - 1;
    do {
        total -= -arr[idx];
        idx--;
    } while (idx >= 0);
    return total;
}

int main(void) {
    int values[2] = {5, 7};
    int outcome = sumArray(values, 2);
    printf("Result: %d\n", outcome);
    return 0;
}