/* simple_add.c
 * Metamorphic variant: subscripting replaced by pointer arithmetic and a
 * heap-allocated operand buffer released on every exit path.
 */
#include <stdio.h>
#include <stdlib.h>

#define OPERAND_COUNT 2

static int add(int a, int b)
{
    return a + b;
}

int main(void)
{
    int *operands = (int *)malloc((size_t)OPERAND_COUNT * sizeof *operands);
    if (operands == NULL) {
        return 1;
    }

    /* Populate the buffer by walking a pointer; no subscripting anywhere. */
    {
        int *fill = operands;
        int *fill_end = operands + OPERAND_COUNT;
        int value = 5;
        while (fill != fill_end) {
            *fill = value;
            value += 2;
            ++fill;
        }
    }

    /* Read the addends back through pointer arithmetic. */
    int result = add(*operands, *(operands + 1));

    printf("Result: %d\n", result);

    free(operands);
    operands = NULL;

    return 0;
}