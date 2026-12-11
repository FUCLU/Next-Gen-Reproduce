// simple_add.c
#include <stdio.h>

long sum_two(long first_num, long second_num) {
    return first_num + second_num;
}

int main() {
    long alpha = 5, beta = 7;
    long outcome = sum_two(alpha, beta);
    long counter = 0;

    while (counter < 1) {
        printf("Result: %ld\n", outcome);
        counter++;
    }

    return 0;
}