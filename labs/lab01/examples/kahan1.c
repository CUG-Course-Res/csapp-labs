#include <stdio.h>

double kahan_sum(double *a, int n) {
    double sum = 0.0;
    double c = 0.0;  // 补偿项
    for (int i = 0; i < n; i++) {
        double y = a[i] - c;
        double t = sum + y;
        c = (t - sum) - y;
        sum = t;
    }
    return sum;
}

int main(void) {
    double arr[1000000];
    for (int i = 0; i < 1000000; i++) {
        arr[i] = 1e-6;  // 1000000个1e-6
    }

    double naive = 0.0;
    for (int i = 0; i < 1000000; i++) naive += arr[i];

    double ksum = kahan_sum(arr, 1000000);

    printf("Naive sum = %.17g\n", naive);
    printf("Kahan sum = %.17g\n", ksum);

    return 0;
}
