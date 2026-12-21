#include <float.h>
#include <math.h>
#include <stdio.h>

enum { term_count = 1000000 };

static float naive_sum(void)
{
    float sum = 1.0f;

    for (int i = 1; i < term_count; ++i) {
        sum += 1.0e-6f;
    }
    return sum;
}

static float kahan_sum(void)
{
    float sum = 1.0f;
    float compensation = 0.0f;

    for (int i = 1; i < term_count; ++i) {
        const float value = 1.0e-6f - compensation;
        const float next = sum + value;
        compensation = (next - sum) - value;
        sum = next;
    }
    return sum;
}

int main(void)
{
    const double exact = 1.0 + (term_count - 1) * 1.0e-6;
    const float naive = naive_sum();
    const float kahan = kahan_sum();

    printf("exact = %.9f\n", exact);
    printf("naive = %.9f error = %.9f\n", naive,
           fabs((double)naive - exact));
    printf("kahan = %.9f error = %.9f\n", kahan,
           fabs((double)kahan - exact));
    printf("FLT_EPSILON = %.9g\n", FLT_EPSILON);

    return fabs((double)kahan - exact) < fabs((double)naive - exact) ? 0 : 1;
}
