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
        sum += (sin(x) + sin(next)) / 2 * (next - x);
        x = next;
    }
    return a <= b ? sum : -sum;
}

static void quick_sort(int *array, int left, int right)
{
    while (left < right) {
        int i = left;
        int j = right;
        int pivot = array[left + (right - left) / 2];
        while (i <= j) {
            while (array[i] < pivot)
                i++;
            while (array[j] > pivot)
                j--;
            if (i <= j) {
                int temp = array[i];
                array[i] = array[j];
                array[j] = temp;
                i++;
                j--;
            }
        }
        if (j - left < right - i) {
            quick_sort(array, left, j);
            left = i;
        } else {
            quick_sort(array, i, right);
            right = j;
        }
    }
}

int *Sort(int *array)
{
    quick_sort(array, 1, array[0]);
    return array;
}
