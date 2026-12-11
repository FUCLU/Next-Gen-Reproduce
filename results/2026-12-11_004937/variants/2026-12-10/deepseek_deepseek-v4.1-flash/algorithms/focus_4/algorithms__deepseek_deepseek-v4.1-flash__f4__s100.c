#include <stdio.h>
#include <string.h>

// Fibonacci using recursion and switch instead of if
static inline int fib_calc(int num) {
    switch (num <= 1) {
        case 1: return num;
        default: return fib_calc(num - 1) + fib_calc(num - 2);
    }
}

// Prime check using switch and while loop
static inline int is_prime(int num) {
    switch (num < 2) {
        case 1: return 0;
        default: break;
    }
    int i = 2;
    while (i * i <= num) {
        switch (num % i) {
            case 0: return 0;
            default: break;
        }
        i++;
    }
    return 1;
}

// Bubble sort using while loops and switch
static inline void bubble_sort(int list[], int count) {
    int i = 0;
    while (i < count - 1) {
        int j = 0;
        while (j < count - i - 1) {
            switch (list[j] > list[j + 1]) {
                case 1: {
                    int temp = list[j];
                    list[j] = list[j + 1];
                    list[j + 1] = temp;
                    break;
                }
                default: break;
            }
            j++;
        }
        i++;
    }
}

// Find maximum using while loop and switch
static inline int find_max(int list[], int count) {
    int max_val = list[0];
    int i = 1;
    while (i < count) {
        switch (list[i] > max_val) {
            case 1: max_val = list[i]; break;
            default: break;
        }
        i++;
    }
    return max_val;
}

// Reverse string using while loop
static inline void reverse_string(char *s) {
    int len = strlen(s);
    int i = 0;
    while (i < len / 2) {
        char temp = s[i];
        s[i] = s[len - 1 - i];
        s[len - 1 - i] = temp;
        i++;
    }
}

// Factorial using switch instead of if
static inline long factorial(int num) {
    switch (num <= 1) {
        case 1: return 1;
        default: return num * factorial(num - 1);
    }
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fib_calc(10));

    // Test prime check
    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int i = 0;
    while (i < 6) {
        switch (is_prime(nums[i])) {
            case 1: printf("%d ", nums[i]); break;
            default: break;
        }
        i++;
    }
    printf("\n");

    // Test sorting
    int array[] = {64, 25, 12, 22, 11, 90, 5};
    int len = 7;
    bubble_sort(array, len);
    printf("Sorted array: ");
    i = 0;
    while (i < len) {
        printf("%d ", array[i]);
        i++;
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", find_max(array, len));

    // Test string reverse
    char text[] = "Hello World";
    reverse_string(text);
    printf("Reversed: %s\n", text);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}