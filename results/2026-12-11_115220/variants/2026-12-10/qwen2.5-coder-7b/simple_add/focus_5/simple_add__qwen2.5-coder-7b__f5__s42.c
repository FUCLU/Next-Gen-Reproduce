#include <stdio.h>

int add(int* a, int* b) {
    return *a + *b;
}

int main() {
    int x = 5, y = 7;
    int* ptr_x = &x;
    int* ptr_y = &y;
    int result = add(ptr_x, ptr_y);
    printf("Result: %d\n", result);
    return 0;
}