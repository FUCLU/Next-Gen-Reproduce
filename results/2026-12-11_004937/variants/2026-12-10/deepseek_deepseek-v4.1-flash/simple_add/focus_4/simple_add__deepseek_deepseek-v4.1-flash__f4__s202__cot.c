// simple_add.c
#include <stdio.h>

enum operation {
    OP_ADD = 1
};

static inline int add_ints(int a, int b) {
    return a + b;
}

static inline int compute_result(int op, int a, int b) {
    switch (op) {
        case OP_ADD:
            return add_ints(a, b);
        default:
            return 0;
    }
}

int main() {
    int lhs = 5;
    int rhs = 7;
    int result = compute_result(OP_ADD, lhs, rhs);
    printf("Result: %d\n", result);
    return 0;
}