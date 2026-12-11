#include <stdio.h>

static inline int compute_sum(int first, int second) {
    return first + second;
}

static inline void print_result(int value) {
    printf("Result: %d\n", value);
}

int main(void) {
    int left_val = 5;
    int right_val = 7;
    int total = 0;
    int option = 1;

    switch (option) {
        case 1:
            total = compute_sum(left_val, right_val);
            break;
        default:
            total = 0;
            break;
    }

    int counter = 0;
    do {
        print_result(total);
        counter++;
    } while (counter < 1);

    return 0;
}