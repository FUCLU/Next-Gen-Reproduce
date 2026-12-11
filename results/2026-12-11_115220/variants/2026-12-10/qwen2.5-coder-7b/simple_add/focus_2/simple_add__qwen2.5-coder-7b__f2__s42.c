Here's a transformed version of the C code that meets your requirements:

// transformed_add.c
#include <stdio.h>

int add(int arr[], int size) {
    int sum = 0;
    for (int i = size - 1; i >= 0; i--) {
        sum += arr[i];
    }
    return sum;
}

int main() {
    int values[2] = {5, 7};
    int result = add(values, 2);
    printf("Result: %d\n", result);
    return 0;
}

Explanation of changes:
1. The `add` function now takes an array and its size as arguments.
2. The function uses a backward loop (`for (int i = size - 1; i >= 0; i--)`) instead of a forward loop.
3. The variables `x` and `y` are replaced with an array `values` to hold the numbers.
4. The loop iterates over the array in reverse order, adding each element to the sum.
5. The `main` function initializes the array `values` with the numbers 5 and 7.
6. The output remains the same: "Result: 12".