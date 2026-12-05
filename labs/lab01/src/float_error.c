#include <float.h>
#include <math.h>
#include <stdio.h>

static float naive_sum(const float *values, size_t count)
{
    float sum = 0.0f;
    for (size_t i = 0; i < count; ++i) {
        sum += values[i];
    }
    return sum;
}

static float kahan_sum(const float *values, size_t count)
{
    float sum = 0.0f;
    float compensation = 0.0f;

    for (size_t i = 0; i < count; ++i) {
        const float corrected = values[i] - compensation;
        const float next = sum + corrected;
        compensation = (next - sum) - corrected;
        sum = next;
    }
    return sum;
}

int main(void)
{
    enum { count = 1000000 };
    float values[count];

    for (size_t i = 0; i < count; ++i) {
        values[i] = (i == 0) ? 1.0f : 1.0e-6f;
    }

    const double exact = 1.0 + (double)(count - 1) * 1.0e-6;
    const float naive = naive_sum(values, count);
    const float compensated = kahan_sum(values, count);

    printf("exact      = %.9f\n", exact);
    printf("naive      = %.9f (error %.9f)\n", naive,
           fabs((double)naive - exact));
    printf("Kahan      = %.9f (error %.9f)\n", compensated,
           fabs((double)compensated - exact));
    printf("FLT_EPSILON= %.9g\n", FLT_EPSILON);
    return compensated > naive ? 0 : 1;
}
