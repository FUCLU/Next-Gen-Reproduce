/* simple_add.c
 * Metamorphic variant: array subscripting replaced by pointer arithmetic
 * (walking pointers); buffer handling reorganized around a single
 * pointer-walk traversal over an operand buffer.
 *
 * Observable behaviour is unchanged:
 *   stdout : "Result: 12\n"
 *   exit   : 0
 */
#include <stdio.h>

static int add(int a, int b)
{
    return a + b;
}

int main(void)
{
    /* Operand storage is filled exclusively through a moving pointer. */
    int operands[2];
    int *writer = operands;

    *writer = 5;
    ++writer;
    *writer = 7;

    /* Walk the buffer with a moving reader pointer; no subscripting. */
    int total = 0;
    int *reader = operands;
    int *const sentinel = operands + 2;

    while (reader != sentinel) {
        total = add(total, *reader);
        ++reader;
    }

    printf("Result: %d\n", total);
    return 0;
}