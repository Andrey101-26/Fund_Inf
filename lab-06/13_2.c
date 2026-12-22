// Вариант 13. Умножить элементы верхнего треугольника матрицы
// на максимальный элемент нижнего. Главная диагональ входит в оба.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int read_matrix(int *a, size_t n) {
    for (size_t i = 0; i < n * n; i++) {
        if (scanf("%d", &a[i]) != 1) {
            return 0;
        }
    }
    return 1;
}

// Максимум нижнего треугольника
int lower_max(const int *a, size_t n) {
    int max = a[0];
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j <= i; j++) {
            if (a[i * n + j] > max) {
                max = a[i * n + j];
            }
        }
    }
    return max;
}

long long result_element(int value, size_t i, size_t j, int max) {
    if (j >= i) {
        return (long long)value * max;
    }
    return value;
}

void print_result(const int *a, size_t n, int max) {
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < n; j++) {
            if (j > 0) {
                putchar(' ');
            }
            printf("%lld", result_element(a[i * n + j], i, j, max));
        }
        putchar('\n');
    }
}

int main(void) {
    size_t n;
    int status;

    while ((status = scanf("%zu", &n)) == 1) {
        if (n == 0 || n > SIZE_MAX / sizeof(int) / n) {
            return 1;
        }

        int *a = malloc(n * n * sizeof(int));
        if (a == NULL) {
            return 1;
        }
        if (!read_matrix(a, n)) {
            free(a);
            return 1;
        }

        int max = lower_max(a, n);
        print_result(a, n, max);
        free(a);
    }
    return status != EOF || ferror(stdin);
}
