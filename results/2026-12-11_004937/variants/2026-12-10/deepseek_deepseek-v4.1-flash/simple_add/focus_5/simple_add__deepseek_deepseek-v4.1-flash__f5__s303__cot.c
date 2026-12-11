/*
 * simple_add.c -- metamorphic C99 variant.
 *
 * Transformation focus:
 *   - All array subscripting replaced with explicit pointer arithmetic
 *     and pointer-walking loops.
 *   - Output buffer handling reorganized around a dynamically allocated
 *     buffer with a stack fallback and a guaranteed free() on every
 *     exit path.
 *
 * Observable behaviour is unchanged: stdout is exactly "Result: 12\n"
 * and the process exits with status 0.
 */

#include <stdio.h>
#include <stdlib.h>

/* Single source of truth for the output buffer capacity, shared by the
 * stack fallback buffer and the heap allocation so the bounds can never
 * drift apart. */
#define OUT_BUF_CAP 64

/*
 * add -- sum two integers.
 *
 * The operands are stored into a two-element array and then read back by
 * walking a pointer across that array rather than by subscripting it.
 */
static int add(int a, int b)
{
    int operands[2];
    int *slot = operands;

    *slot = a;          /* operands[0] */
    *(slot + 1) = b;    /* operands[1] */

    int total = 0;
    int *walk = operands;
    int *const stop = operands + 2;

    while (walk < stop) {
        total += *walk;
        ++walk;
    }

    return total;
}

int main(void)
{
    const char *const fmt = "Result: %d\n";
    int x = 5;
    int y = 7;
    int result = add(x, y);

    /* Heap-first buffer strategy with a stack fallback, so that a failed
     * allocation still yields the required output and exit status. */
    char fallback_buf[OUT_BUF_CAP];
    char *heap_buf = (char *)malloc(OUT_BUF_CAP);
    char *buf = (heap_buf != NULL) ? heap_buf : fallback_buf;

    int written = snprintf(buf, OUT_BUF_CAP, fmt, result);
    if (written < 0 || written >= OUT_BUF_CAP) {
        /* Unreachable for this format/capacity pair, but keeps the
         * output contract intact without leaking the heap buffer. */
        free(heap_buf);
        heap_buf = NULL;
        printf(fmt, result);
        return 0;
    }

    /* Explicit null-termination at the end of the formatted text. */
    *(buf + written) = '\0';

    /* Emit the buffer byte by byte using a walking pointer, bounded by a
     * pointer to the terminating '\0'. */
    char *cursor = buf;
    char *const end = buf + written;
    while (cursor != end) {
        fputc(*cursor, stdout);
        ++cursor;
    }

    free(heap_buf);
    heap_buf = NULL;
    buf = NULL;

    return 0;
}