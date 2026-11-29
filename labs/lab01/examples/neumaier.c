#include <stdio.h>
#include <math.h>

void kahan_sum(double *a, int n, double *sum_out) {
    double sum = 0.0;
    double c = 0.0; // 补偿项
    for (int i = 0; i < n; i++) {
        double y = a[i] - c;
        double t = sum + y;
        c = (t - sum) - y;
        sum = t;
    }
    *sum_out = sum;
}

void neumaier_sum(double *a, int n, double *sum_out) {
    double sum = 0.0;
    double c = 0.0;
    for (int i = 0; i < n; i++) {
        double t = sum + a[i];
        if (fabs(sum) >= fabs(a[i]))
            c += (sum - t) + a[i];
        else
            c += (a[i] - t) + sum;
        sum = t;
    }
    *sum_out = sum + c;
}

int main() {
    double a[4] = {1e16, 1.0, -1e16, 1.0};
    int n = 4;

    double naive = 0.0, kahan = 0.0, neumaier = 0.0;

    // 普通求和
    for (int i = 0; i < n; i++) naive += a[i];

    // Kahan求和
    kahan_sum(a, n, &kahan);

    // Neumaier求和
    neumaier_sum(a, n, &neumaier);

    printf("Naive sum    = %.17g\n", naive);
    printf("Kahan sum    = %.17g\n", kahan);
    printf("Neumaier sum = %.17g\n", neumaier);

    return 0;
}
