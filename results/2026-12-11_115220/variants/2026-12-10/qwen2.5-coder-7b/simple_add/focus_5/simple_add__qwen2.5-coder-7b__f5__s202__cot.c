/* simple_add.c */
#include <stdio.h>

int add(int a, int b) {
    return a + b;
}

int main() {
    int x = 5, y = 7;
    int result = add(x, y);
    char buffer[10];
    int buffer_index = 0;
    buffer[buffer_index++] = 'R';
    buffer[buffer_index++] = 'e';
    buffer[buffer_index++] = 's';
    buffer[buffer_index++] = 'u';
    buffer[buffer_index++] = 'l';
    buffer[buffer_index++] = 't';
    buffer[buffer_index++] = ':';
    buffer[buffer_index++] = ' ';
    buffer[buffer_index++] = '1';
    buffer[buffer_index++] = '2';
    buffer[buffer_index++] = '\n';
    buffer[buffer_index] = '\0';
    printf("%s", buffer);
    return 0;
}