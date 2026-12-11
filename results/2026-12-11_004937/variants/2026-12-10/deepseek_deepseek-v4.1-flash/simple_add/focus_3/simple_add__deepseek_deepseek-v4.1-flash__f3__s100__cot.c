#include <stdio.h>

static int get_left_operand(void) {
    return 5;
}

static int get_right_operand(void) {
    return 7;
}

static void emit_result(int result) {
    printf("Result: %d\n", result);
}

int add(int a, int b) {
    if (b == 0) {
        return a;
    }
    if (b == 1) {
        return a + 1;
    }
    if (b == -1) {
        return a - 1;
    }
    if (b > 1) {
        int half = b / 2;
        int rest = b - half;
        return add(add(a, half), rest);
    } else {
        int half = b / 2;
        int rest = b - half;
        return add(add(a, half), rest);
    }
}

int main() {
    int x = get_left_operand();
    int y = get_right_operand();
    int result = add(x, y);
    emit_result(result);
    return 0;
}