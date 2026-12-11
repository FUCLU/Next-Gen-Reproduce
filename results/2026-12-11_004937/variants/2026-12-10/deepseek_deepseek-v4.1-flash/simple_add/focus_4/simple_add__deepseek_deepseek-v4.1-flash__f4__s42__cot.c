/* simple_add.c — semantics-preserving metamorphic variant
 *
 * Contract preserved:
 *   - stdout: exactly "Result: 12\n"
 *   - exit code: 0
 *   - no CLI arguments, empty stdin
 *
 * Structural changes:
 *   - arithmetic extracted into `static inline` helpers
 *     (never bare `inline`, which breaks C99 `-std=c99` linking under GCC -O2)
 *   - former single-path computation expressed as a `switch` dispatch
 *     with explicit `break` semantics and a `default` case
 *   - local variables renamed/split; independent branches reordered
 */

#include <stdio.h>

/* --- Extracted helpers (static inline only) ---------------------------- */

static inline int add(int a, int b)
{
    return a + b;
}

static inline int subtract(int a, int b)
{
    return a - b;
}

/*
 * Dispatch routine: the operation selector is resolved via a switch
 * statement (replacing an equivalent if/else-if chain). Each case
 * terminates with `break`; the `default` case yields 0 exactly as the
 * original fall-through path would.
 */
static inline int apply_op(int op, int a, int b)
{
    int r;

    switch (op) {
    case 0:
        r = add(a, b);
        break;
    case 1:
        r = subtract(a, b);
        break;
    default:
        r = 0;
        break;
    }

    return r;
}

/* --- Entry point ------------------------------------------------------- */

int main(void)
{
    int x = 5;
    int y = 7;
    int result = apply_op(0, x, y);

    printf("Result: %d\n", result);
    return 0;
}