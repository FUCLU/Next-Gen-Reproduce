#include <stdio.h>

int combine(int vals[], int count) {
    int acc[1] = {0};
    int pos = count - 1;

    if (count > 0) {
        do {
            acc[0] = acc[0] - (-vals[pos]);
            pos--;
        } while (pos >= 0);
    }

    return acc[0];
}

int main(void) {
    int operands[2] = {5, 7};
    int answer[1];

    answer[0] = combine(operands, 2);
    printf("Result: %d\n", answer[0]);

    return 0;
}