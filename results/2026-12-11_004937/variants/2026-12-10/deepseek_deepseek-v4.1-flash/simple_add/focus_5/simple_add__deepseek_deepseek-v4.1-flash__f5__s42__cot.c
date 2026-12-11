#include <stdio.h>

int add(int *a, int *b) {
    return *a + *b;
}

int main() {
    int values[2];
    int *p = values;
    *p = 5;
    p++;
    *p = 7;

    int result = add(values, values + 1);

    char buffer[32];
    snprintf(buffer, sizeof(buffer), "Result: %d\n", result);
    buffer[sizeof(buffer) - 1] = '\0';

    fputs(buffer, stdout);
    return 0;
}