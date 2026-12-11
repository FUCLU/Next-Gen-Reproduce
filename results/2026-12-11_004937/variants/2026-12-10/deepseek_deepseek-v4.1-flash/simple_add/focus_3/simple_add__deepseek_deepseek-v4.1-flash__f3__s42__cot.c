/* simple_add.c */
#include <stdio.h>

static int add_positive(int base, unsigned int count) {
    if (count == 0u) {
        return base;
    }
    if (count == 1u) {
        return base + 1;
    }
    {
        unsigned int half = count / 2u;
        int partial = add_positive(base, half);
        return add_positive(partial, count - half);
    }
}

static int sub_positive(int base, unsigned int count) {
    if (count == 0u) {
        return base;
    }
    if (count == 1u) {
        return base - 1;
    }
    {
        unsigned int half = count / 2u;
        int partial = sub_positive(base, half);
        return sub_positive(partial, count - half);
    }
}

static int add_recursive(int a, int b) {
    if (b == 0) {
        return a;
    }
    if (b > 0) {
        return add_positive(a, (unsigned int)b);
    }
    {
        unsigned int magnitude = (unsigned int)(-(b + 1)) + 1u;
        return sub_positive(a, magnitude);
    }
}

static int compute_result(void) {
    int left_operand = 5;
    int right_operand = 7;
    return add_recursive(left_operand, right_operand);
}

int main() {
    int sum_value = compute_result();
    printf("Result: %d\n", sum_value);
    return 0;
}