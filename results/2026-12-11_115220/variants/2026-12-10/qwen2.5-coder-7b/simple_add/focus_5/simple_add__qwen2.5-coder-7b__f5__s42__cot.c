/* simple_add.c */
#include <stdio.h>

int add(int a, int b) {
    return a + b;
}

int main() {
    int x = 5, y = 7;
    int result = add(x, y);
    char buffer[20];
    *(buffer + 0) = 'R';
    *(buffer + 1) = 'e';
    *(buffer + 2) = 's';
    *(buffer + 3) = 'u';
    *(buffer + 4) = 'l';
    *(buffer + 5) = 't';
    *(buffer + 6) = ':';
    *(buffer + 7) = ' ';
    *(buffer + 8) = '0' + result;
    *(buffer + 9) = '\n';
    *(buffer + 10) = '\0';
    printf("%s", buffer);
    return 0;
}