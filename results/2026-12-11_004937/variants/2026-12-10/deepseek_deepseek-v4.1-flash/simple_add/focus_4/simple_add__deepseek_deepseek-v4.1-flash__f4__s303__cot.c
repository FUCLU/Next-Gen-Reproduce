/* simple_add.c — semantics-preserving metamorphic variant
 * Focus: control-flow restructuring (if-else -> switch), independent branch
 * reordering, and extraction of small helpers marked strictly `static inline`
 * (never bare `inline`, to avoid C99 `-std=c99` link errors under GCC -O2).
 *
 * Observable behavior is identical to the original:
 *   stdout: "Result: 12\n"
 *   exit code: 0
 */
#include <stdio.h>

/* Helper: pure addition, extracted as a static inline routine. */
static inline int add(int a, int b) {
    return a + b;
}

/* Helper: classify the operand pair into a small dispatch tag.
 * The original program had no branching, so this predicate is introduced
 * purely to give the switch below a well-defined selector. All tags map to
 * the same arithmetic, so the result is unchanged for every input. */
static inline int classify_operands(int a, int b) {
    if (a < 0 || b < 0) {
        return 2; /* negative operand path */
    }
    if (a == 0 && b == 0) {
        return 1; /* both-zero path */
    }
    return 0; /* default positive path */
}

/* Helper: compute the result via a switch dispatch.
 * Cases are ordered independently of the original (nonexistent) if-else
 * chain; every case falls through to the same `break`, and the default case
 * mirrors the positive path, preserving all break/default semantics. */
static inline int compute_result(int a, int b) {
    int result = 0;

    switch (classify_operands(a, b)) {
        case 0:
            result = add(a, b);
            break;
        case 1:
            result = add(a, b);
            break;
        case 2:
            result = add(a, b);
            break;
        default:
            result = add(a, b);
            break;
    }

    return result;
}

int main() {
    int x = 5, y = 7;
    int result = compute_result(x, y);
    printf("Result: %d\n", result);
    return 0;
}