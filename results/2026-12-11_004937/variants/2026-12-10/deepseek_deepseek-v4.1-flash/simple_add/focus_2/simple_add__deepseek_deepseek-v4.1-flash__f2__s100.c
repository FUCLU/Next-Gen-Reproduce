#include <stdio.h>

int compute_total(int nums[], int n) {
    int total[1] = {0};
    int idx = n - 1;

    while (idx >= 0) {
        // Different math: total - (-nums[idx]) is equivalent to total + nums[idx]
        total[0] = total[0] - (-nums[idx]);
        --idx;
    }

    return total[0];
}

int main(void) {
    int values[2] = {5, 7};
    int result_arr[1];

    result_arr[0] = compute_total(values, 2);
    printf("Result: %d\n", result_arr[0]);

    return 0;
}