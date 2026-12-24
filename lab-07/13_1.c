// Вариант 13. Вывести элементы квадратной матрицы в порядке обхода по диагоналям.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int read_matrix(int *a, size_t n) {
    for (size_t i=0; i<n*n; i++) {
        if (scanf("%d", &a[i])!=1) {
            return 0;
        }
    }
    return 1;
}

// Диагональ, параллельная побочной
void diagonal(const int *a, size_t n, size_t d, size_t shift, int rev) {
    size_t len=n-d;
    for (size_t k=0; k<len; k++) {
        size_t j=rev ? len-1-k : k;
        size_t i=len-1-j;
        printf(" %d", a[(i+shift)*n+j+shift]);
    }
}

// Обход начинается с побочной диагонали
void print_diagonals(const int *a, size_t n) {
    for (size_t i=0; i<n; i++) {
        if (i>0) {
            putchar(' ');
        }
        printf("%d", a[i*n+(n-1-i)]);
    }

    for (size_t d=1; d<n; d++) {
        if (d%2==1) {
            diagonal(a, n, d, 0, 0);
            diagonal(a, n, d, d, 0);
        } else {
            diagonal(a, n, d, d, 1);
            diagonal(a, n, d, 0, 1);
        }
    }
    putchar('\n');
}

int main(void) {
    size_t n;
    int status;

    while ((status=scanf("%zu", &n))==1) {
        if (n==0 || n>SIZE_MAX/sizeof(int)/n) {
            return 1;
        }

        int *a=malloc(n*n*sizeof(int));
        if (a==NULL) {
            return 1;
        }
        if (!read_matrix(a, n)) {
            free(a);
            return 1;
        }

        print_diagonals(a, n);
        free(a);
    }
    return status!=EOF || ferror(stdin);
}
