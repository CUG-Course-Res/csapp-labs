#include <stdio.h>

double kahan_sum(double *a, int n) {
    double sum = 0.0;
    double c = 0.0;  // 补偿项
    for (int i = 0; i < n; i++) {
        double y = a[i] - c;
        double t = sum + y;
        c = (t - sum) - y;  // 更新补偿项
        sum = t;
    }
    return sum;
}

int main(void) {
    double arr[4] = {1e200, 1.0, -1e200, 1.0};
    double naive = 0.0;

    for (int i = 0; i < 4; i++) naive += arr[i];
    double ksum = kahan_sum(arr, 4);

    printf("Naive sum = %.17g\n", naive);
    printf("Kahan sum = %.17g\n", ksum);
    return 0;
}
