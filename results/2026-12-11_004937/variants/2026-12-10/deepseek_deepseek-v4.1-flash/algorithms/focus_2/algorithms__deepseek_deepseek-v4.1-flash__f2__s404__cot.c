#include <stdio.h>
#include <string.h>

/* Fibonacci: the recursive recurrence is replaced by a stack-allocated
   lookup buffer that is filled while the driving counter walks backwards
   from n down to 2. */
int fibonacci(int n) {
    if (n <= 1) return n;
    int seq[n + 1];
    seq[0] = 0;
    seq[1] = 1;
    int slot = 2;
    int idx = n;
    while (idx >= 2) {
        seq[slot] = seq[slot - 1] + seq[slot - 2];
        ++slot;
        --idx;
    }
    return seq[n];
}

/* Primality test: scan candidates from floor(sqrt(n)) downwards.
   The bound test uses n / i to stay algebraically equivalent to i * i <= n
   without introducing any overflow-prone intermediate. */
int is_prime(int n) {
    if (n < 2) return 0;
    int i = 2;
    while (i <= n / i) {
        ++i;
    }
    --i;
    while (i >= 2) {
        if (n % i == 0) return 0;
        --i;
    }
    return 1;
}

/* Bubble sort: the outer pass index runs backwards instead of forwards;
   the inner comparison/swap window is identical, so the sorted result
   and its element order are unchanged. */
void bubble_sort(int arr[], int size) {
    int i = size - 1;
    while (i > 0) {
        int j = 0;
        while (j < i) {
            if (arr[j] > arr[j + 1]) {
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
            ++j;
        }
        --i;
    }
}

/* Maximum: a stack-allocated running-maximum buffer is filled with a
   backward scan, so no scalar accumulator is used. */
int find_max(int arr[], int size) {
    int running[size];
    running[size - 1] = arr[size - 1];
    int i = size - 2;
    while (i >= 0) {
        int next = running[i + 1];
        running[i] = (arr[i] > next) ? arr[i] : next;
        --i;
    }
    return running[0];
}

/* String reversal: two indices close in on each other instead of a
   forward counter indexing from the front. */
void reverse_string(char *str) {
    int len = (int)strlen(str);
    int lo = 0;
    int hi = len - 1;
    while (lo < hi) {
        char temp = str[lo];
        str[lo] = str[hi];
        str[hi] = temp;
        ++lo;
        --hi;
    }
}

/* Factorial: a stack-allocated factor buffer is seeded backwards, then
   folded backwards in place; the scalar product accumulator is removed. */
long factorial(int n) {
    if (n <= 1) return 1;
    long partial[n + 1];
    int i = n;
    while (i >= 1) {
        partial[i] = (long)i;
        --i;
    }
    i = n;
    while (i >= 2) {
        partial[i - 1] = partial[i - 1] * partial[i];
        --i;
    }
    return partial[1];
}

int main() {
    /* Fibonacci test */
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    /* Prime test: flags are computed backwards into a stack buffer and
       then emitted forwards so the printed order is preserved. */
    int numbers[] = {2, 7, 10, 13, 15, 17};
    int prime_flags[6];
    int k = 5;
    while (k >= 0) {
        prime_flags[k] = is_prime(numbers[k]);
        --k;
    }
    printf("Prime numbers: ");
    k = 0;
    while (k < 6) {
        if (prime_flags[k]) {
            printf("%d ", numbers[k]);
        }
        ++k;
    }
    printf("\n");

    /* Sorting test */
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    k = 0;
    while (k < size) {
        printf("%d ", arr[k]);
        ++k;
    }
    printf("\n");

    /* Max test */
    printf("Max value: %d\n", find_max(arr, size));

    /* String reverse test */
    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);

    /* Factorial test */
    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}