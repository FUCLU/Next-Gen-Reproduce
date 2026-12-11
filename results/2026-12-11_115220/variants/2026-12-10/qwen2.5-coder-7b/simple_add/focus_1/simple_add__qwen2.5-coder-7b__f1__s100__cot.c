/* COMPLETE standalone compilable C99 file here — no placeholders or omitted functions */
#include <stdio.h>

int add(int a, int b) {
    return a + b;
}

int main() {
    long x = 5, y = 7;
    long result = add(x, y);
    printf("Result: %ld\n", result);
    return 0;
}