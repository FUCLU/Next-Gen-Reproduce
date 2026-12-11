#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
int calculate_fibonacci(int n) {
    if (n <= 1) return n;
    return calculate_fibonacci(n - 1) + calculate_fibonacci(n - 2);
}

// Kiem tra so nguyen to
int check_prime(int n) {
    if (n < 2) return 0;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return 0;
    }
    return 1;
}

// Sap xep bubble sort
void sort_array(int arr[], int size) {
    for (int i = size - 1; i > 0; i--) {
        for (int j = 0; j < i; j++) {
            if (arr[j] > arr[j + 1]) {
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

// Tim so lon nhat trong mang
int get_max(int arr[], int size) {
    int max = arr[size - 1];
    for (int i = size - 2; i >= 0; i--) {
        if (arr[i] > max) max = arr[i];
    }
    return max;
}

// Dao nguoc chuoi
void reverse_text(char *str) {
    int len = strlen(str);
    for (int i = 0; i < len / 2; i++) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
}

// Tinh giai thua
long calculate_factorial(int n) {
    if (n <= 1) return 1;
    return n * calculate_factorial(n - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", calculate_fibonacci(10));

    // Test prime check
    int integers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        if (check_prime(integers[i])) {
            printf("%d ", integers[i]);
        }
    }
    printf("\n");

    // Test sorting
    int numbers[] = {64, 25, 12, 22, 11, 90, 5};
    int count = 7;
    sort_array(numbers, count);
    printf("Sorted array: ");
    for (int i = 0; i < count; i++) {
        printf("%d ", numbers[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", get_max(numbers, count));

    // Test string reverse
    char message[] = "Hello World";
    reverse_text(message);
    printf("Reversed: %s\n", message);

    // Test factorial
    printf("Factorial(6) = %ld\n", calculate_factorial(6));

    return 0;
}