#include <stdio.h>
#include <string.h>

static inline int fib_alt(int val) {
    switch (val <= 1) {
        case 1:
            return val;
        default:
            return fib_alt(val - 1) + fib_alt(val - 2);
    }
}

static inline int prime_alt(int val) {
    switch (val < 2) {
        case 1:
            return 0;
        default:
            break;
    }

    int div = 2;
    while (div * div <= val) {
        switch (val % div == 0) {
            case 1:
                return 0;
            default:
                break;
        }
        div++;
    }
    return 1;
}

static inline void sort_alt(int data[], int count) {
    int outer = 0;
    while (outer < count - 1) {
        int inner = 0;
        while (inner < count - outer - 1) {
            switch (data[inner] > data[inner + 1]) {
                case 1: {
                    int tmp = data[inner];
                    data[inner] = data[inner + 1];
                    data[inner + 1] = tmp;
                    break;
                }
                default:
                    break;
            }
            inner++;
        }
        outer++;
    }
}

static inline int max_alt(int data[], int count) {
    int best = data[0];
    int idx = 1;
    while (idx < count) {
        switch (data[idx] > best) {
            case 1:
                best = data[idx];
                break;
            default:
                break;
        }
        idx++;
    }
    return best;
}

static inline void rev_alt(char *text) {
    int length = strlen(text);
    int left = 0;
    while (left < length / 2) {
        char tmp = text[left];
        text[left] = text[length - 1 - left];
        text[length - 1 - left] = tmp;
        left++;
    }
}

static inline long fact_alt(int val) {
    switch (val <= 1) {
        case 1:
            return 1;
        default:
            return val * fact_alt(val - 1);
    }
}

int main(void) {
    printf("Fibonacci(10) = %d\n", fib_alt(10));

    int vals[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int pos = 0;
    while (pos < 6) {
        switch (prime_alt(vals[pos])) {
            case 1:
                printf("%d ", vals[pos]);
                break;
            default:
                break;
        }
        pos++;
    }
    printf("\n");

    int nums[] = {64, 25, 12, 22, 11, 90, 5};
    int len = 7;
    sort_alt(nums, len);
    printf("Sorted array: ");
    int k = 0;
    do {
        printf("%d ", nums[k]);
        k++;
    } while (k < len);
    printf("\n");

    printf("Max value: %d\n", max_alt(nums, len));

    char phrase[] = "Hello World";
    rev_alt(phrase);
    printf("Reversed: %s\n", phrase);

    printf("Factorial(6) = %ld\n", fact_alt(6));

    return 0;
}