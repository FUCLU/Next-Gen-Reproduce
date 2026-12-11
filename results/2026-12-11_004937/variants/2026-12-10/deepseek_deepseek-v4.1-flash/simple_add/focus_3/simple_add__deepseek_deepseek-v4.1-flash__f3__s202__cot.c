/* simple_add.c
 *
 * Semantics-preserving metamorphic variant of the benchmark.
 *
 * Observable behaviour is byte-for-byte identical to the original:
 * with no CLI arguments and empty stdin the program writes exactly
 * "Result: 12\n" to stdout and terminates with exit status 0.
 *
 * Structural changes performed:
 *   - The arithmetic core is expressed as a *bounded* recursive function
 *     with explicit base cases.  A depth budget is threaded through every
 *     recursive call, so the recursion is guaranteed to terminate for any
 *     input pair and the stack can never overflow.
 *   - The monolithic body of main() is decomposed into small, cohesive
 *     helper functions, each with a single responsibility.
 *   - The public arithmetic helper `add(int, int)` keeps its original
 *     signature and linkage.
 */

#include <stdio.h>

/* Hard upper bound on the recursion depth of the addition core.  One unit
 * of budget is consumed per recursive call; once the budget is exhausted
 * the function falls back to the native '+' operator, which keeps the
 * recursion finite for every possible input pair. */
#define ADD_RECURSION_BUDGET 1024u

/* --------------------------------------------------------------------- */
/* Recursive core: add_bounded(a, b, budget) == a + b                     */
/*                                                                        */
/* Base cases:                                                            */
/*   1. b == 0        -> the accumulator already holds the sum.           */
/*   2. budget == 0u  -> out of fuel, fall back to the native operator.   */
/*                                                                        */
/* Recursive step: transfer one unit from b to a, spending one unit of    */
/* budget, until b reaches zero.  Handles negative b symmetrically.       */
/* --------------------------------------------------------------------- */
static int add_bounded(int a, int b, unsigned int budget)
{
    if (b == 0) {
        return a;                                  /* base case 1: done  */
    }
    if (budget == 0u) {
        return a + b;                              /* base case 2: guard */
    }
    if (b > 0) {
        return add_bounded(a + 1, b - 1, budget - 1u);
    }
    return add_bounded(a - 1, b + 1, budget - 1u);
}

/* Arithmetic helper: signature and linkage preserved from the original. */
int add(int a, int b)
{
    return add_bounded(a, b, ADD_RECURSION_BUDGET);
}

/* --------------------------------------------------------------------- */
/* Cohesive helpers that replace the monolithic body of main().           */
/* --------------------------------------------------------------------- */

/* Left operand used by the benchmark. */
static int operand_left(void)
{
    return 5;
}

/* Right operand used by the benchmark. */
static int operand_right(void)
{
    return 7;
}

/* Computes the value that will be reported. */
static int compute_result(void)
{
    int x = operand_left();
    int y = operand_right();
    int result = add(x, y);
    return result;
}

/* Emits the single, contractually fixed line of output. */
static void report_result(int result)
{
    printf("Result: %d\n", result);
}

int main(void)
{
    int result = compute_result();
    report_result(result);
    return 0;
}