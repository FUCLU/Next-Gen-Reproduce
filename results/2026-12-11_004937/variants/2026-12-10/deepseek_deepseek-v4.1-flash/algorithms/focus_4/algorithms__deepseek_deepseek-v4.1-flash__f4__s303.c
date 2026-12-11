#include <stdio.h>
#include <string.h>

static inline int fibo(int num) {
    switch (num <= 1) {
        case 1: return num;
        default: return fibo(num - 1) + fibo(num - 2);
    }
}

static inline int prime_check(int val) {
    switch (val < 2) {
        case 1: return 0;
        default: {
            int div = 2;
            while (div * div <= val) {
                switch (val % div == 0) {
                    case 1: return 0;
                }
                div++;
            }
            return 1;
        }
    }
}

static inline void bubble_sort(int list[], int total) {
    int outer = 0;
    while (outer < total - 1) {
        int inner = 0;
        while (inner < total - outer - 1) {
            switch (list[inner] > list[inner + 1]) {
                case 1: {
                    int tmp = list[inner];
                    list[inner] = list[inner + 1];
                    list[inner + 1] = tmp;
                } break;
            }
            inner++;
        }
        outer++;
    }
}

static inline int max_value(int list[], int total) {
    int mx = list[0];
    int idx = 1;
    while (idx < total) {
        switch (list[idx] > mx) {
            case 1: mx = list[idx]; break;
        }
        idx++;
    }
    return mx;
}

static inline void reverse_text(char *text) {
    int len = strlen(text);
    int idx = 0;
    while (idx < len / 2) {
        char tmp = text[idx];
        text[idx] = text[len - 1 - idx];
        text[len - 1 - idx] = tmp;
        idx++;
    }
}

static inline long fact(int num) {
    switch (num <= 1) {
        case 1: return 1;
        default: return num * fact(num - 1);
    }
}

int main(void) {
    printf("Fibonacci(10) = %d\n", fibo(10));

    int primes[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int pidx = 0;
    while (pidx < 6) {
        switch (prime_check(primes[pidx])) {
            case 1: printf("%d ", primes[pidx]); break;
        }
        pidx++;
    }
    printf("\n");

    int data[] = {64, 25, 12, 22, 11, 90, 5};
    int count = 7;
    bubble_sort(data, count);
    printf("Sorted array: ");
    int ppos = 0;
    do {
        printf("%d ", data[ppos]);
        ppos++;
    } while (ppos < count);
    printf("\n");

    printf("Max value: %d\n", max_value(data, count));

    char message[] = "Hello World";
    reverse_text(message);
    printf("Reversed: %s\n", message);

    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}