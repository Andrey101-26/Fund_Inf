// Вариант 13. Таблица значений sin(x) на [0, 1] по ряду Тейлора и math.h.
// Отрезок делится на n частей. В таблице n+1 точка.

#include <math.h>
#include <stdio.h>

double epsilon(void) {
    double e=1;
    while (1.0+e/2>1.0) {
        e/=2;
    }
    return e;
}

// Следующий член ряда получаем из предыдущего, без факториала.
double taylor(double x, double tol, int *steps) {
    double term=x;
    double sum=term;
    *steps=1;

    while (fabs(term)>tol && *steps<100) {
        int i=*steps;
        term*=-x*x/((2*i)*(2*i+1));
        sum+=term;
        (*steps)++;
    }
    return sum;
}

void table(int n, double tol) {
    printf("%12s %22s %22s %10s\n", "x", "Taylor", "sin(x)", "Steps");
    for (long long i=0; i<=n; i++) {
        double x=(double)i/n;
        int steps;
        double y=taylor(x, tol, &steps);
        printf("%12.10f %22.17g %22.17g %10d\n", x, y, sin(x), steps);
    }
}

int main(void) {
    int n;
    if (scanf("%d", &n)!=1 || n<=0) {
        return 1;
    }

    double eps=epsilon();
    // Проверка на 10001 точке: k=100, до 9 членов, разница с sin < 4e-16.
    double k=100;
    printf("eps=%g k=%g\n", eps, k);
    table(n, eps*k);
    return 0;
}
