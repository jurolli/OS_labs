#include "contract.h"
#include <math.h>

float SinIntegral(float a, float b, float step)
{
    if (!isfinite(a) || !isfinite(b) || !isfinite(step) || step <= 0)
        return NAN;
    double sum = 0;
    double x = fmin(a, b);
    double end = fmax(a, b);
    while (x < end) {
        double next = fmin(x + step, end);
        if (next == x)
            return NAN;
        sum += sin((x + next) / 2) * (next - x);
        x = next;
    }
    return a <= b ? sum : -sum;
}

int *Sort(int *array)
{
    for (int end = array[0]; end > 1; end--) {
        int changed = 0;
        for (int i = 1; i < end; i++) {
            if (array[i] > array[i + 1]) {
                int temp = array[i];
                array[i] = array[i + 1];
                array[i + 1] = temp;
                changed = 1;
            }
        }
        if (!changed)
            break;
    }
    return array;
}
