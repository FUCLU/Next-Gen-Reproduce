/* simple_add.c */
#include <stdio.h>
#include <stdlib.h>

static int add_values(int lhs, int rhs) {
    return lhs + rhs;
}

int main(void) {
    int left_val = 5, right_val = 7;
    int sum = add_values(left_val, right_val);

    const size_t cap = 64;
    char *buf = (char *)malloc(cap);
    if (buf == NULL) {
        /* Fallback to direct printf to preserve exact output and exit code. */
        printf("Result: %d\n", sum);
        return 0;
    }

    int written = snprintf(buf, cap, "Result: %d\n", sum);
    if (written < 0 || (size_t)written >= cap) {
        /* Fallback if formatting fails or truncates. */
        free(buf);
        printf("Result: %d\n", sum);
        return 0;
    }

    /* Pointer-based traversal of the formatted buffer. */
    char *p = buf;
    char *end = buf + written;
    while (p < end) {
        if (putchar((unsigned char)*p) == EOF) {
            free(buf);
            return 0;
        }
        ++p;
    }

    free(buf);
    return 0;
}