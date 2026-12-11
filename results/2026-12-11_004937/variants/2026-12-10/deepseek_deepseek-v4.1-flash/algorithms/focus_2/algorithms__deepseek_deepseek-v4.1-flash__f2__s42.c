#include <stdio.h>
#include <string.h>

// Fibonacci using array and iterative approach
int fib_calc(int n) {
    int fib_arr[100]; // array instead of scalars
    fib_arr[0] = 0;
    fib_arr[1] = 1;
    for (int i = 2; i <= n; i++) {
        fib_arr[i] = fib_arr[i - 1] + fib_arr[i - 2];
    }
    return fib_arr[n];
}

// Prime check using backward iteration
int check_prime(int n) {
    if (n < 2) return 0;
    for (int i = n - 1; i >= 2; i--) {
        if (n % i == 0) return 0;
    }
    return 1;
}

// Sort using selection sort with backward iteration
void sort_arr(int arr[], int size) {
    for (int i = size - 1; i > 0; i--) {
        int max_idx = i;
        for (int j = i - 1; j >= 0; j--) {
            if (arr[j] > arr[max_idx]) {
                max_idx = j;
            }
        }
        int temp = arr[i];
        arr[i] = arr[max_idx];
        arr[max_idx] = temp;
    }
}

// Find max using backward iteration and array for max value
int get_max(int arr[], int size) {
    int max_val[1]; // array instead of scalar
    max_val[0] = arr[size - 1];
    for (int i = size - 2; i >= 0; i--) {
        if (arr[i] > max_val[0]) {
            max_val[0] = arr[i];
        }
    }
    return max_val[0];
}

// Reverse string using two pointers moving inward
void flip_string(char *str) {
    int len = strlen(str);
    int left = 0;
    int right = len - 1;
    while (left < right) {
        char temp = str[left];
        str[left] = str[right];
        str[right] = temp;
        left++;
        right--;
    }
}

// Factorial using backward loop and array
long fact_calc(int n) {
    long fact_arr[1]; // array instead of scalar
    fact_arr[0] = 1;
    for (int i = n; i >= 2; i--) {
        fact_arr[0] *= i;
    }
    return fact_arr[0];
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fib_calc(10));

    // Test prime check
    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int prime_list[6];
    int p_count = 0;
    for (int i = 5; i >= 0; i--) {
        if (check_prime(nums[i])) {
            prime_list[p_count++] = nums[i];
        }
    }
    for (int i = p_count - 1; i >= 0; i--) {
        printf("%d ", prime_list[i]);
    }
    printf("\n");

    // Test sorting
    int array[] = {64, 25, 12, 22, 11, 90, 5};
    int len = 7;
    sort_arr(array, len);
    printf("Sorted array: ");
    for (int i = 0; i < len; i++) {
        printf("%d ", array[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", get_max(array, len));

    // Test string reverse
    char text[] = "Hello World";
    flip_string(text);
    printf("Reversed: %s\n", text);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact_calc(6));

    return 0;
}