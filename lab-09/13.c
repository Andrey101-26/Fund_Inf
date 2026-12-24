// Вариант 13. Решить уравнения 13, 14 и 15 тремя методами.
// Для каждого корня вывести табличное значение, оценку ошибки и число шагов.

#include <math.h>
#include <stdio.h>

typedef double (*Func)(double);
const double eps=1e-8;

double f13(double x) {
    return x*tan(x)-1.0/3;
}

double df13(double x) {
    return tan(x)+x/(cos(x)*cos(x));
}

// Усредняем с x, иначе модуль производной при x=0.2 больше единицы.
double phi13(double x) {
    return (x+atan(1/(3*x)))/2;
}

// tg(x/2)-ctg(x/2)=-2*ctg(x)
double f14(double x) {
    return x-2*cos(x)/sin(x);
}

double df14(double x) {
    return 1+2/(sin(x)*sin(x));
}

double phi14(double x) {
    return (x+atan(2/x))/2;
}

double phi15(double x) {
    return 0.4+atan(sqrt(x));
}

double f15(double x) {
    return phi15(x)-x;
}

double df15(double x) {
    return 1/(2*sqrt(x)*(1+x))-1;
}

double bisect(Func f, double a, double b, int *steps) {
    *steps=0;
    while (b-a>=eps) {
        double x=(a+b)/2;
        (*steps)++;
        if (f(x)==0) {
            return x;
        }
        if (f(a)*f(x)>0) {
            a=x;
        } else {
            b=x;
        }
    }
    return (a+b)/2;
}

// Все три phi оставляют x на заданном отрезке.
// 13: phi'=(1-3/(1+9x²))/2, |phi'|<0.61.
// 14: phi'=(1-2/(4+x²))/2, |phi'|<=0.375.
// 15: phi'=1/(2*sqrt(x)*(1+x)), |phi'|<=0.25.
double iterate(Func phi, double x, int *steps) {
    for (*steps=1; *steps<=100; (*steps)++) {
        double next=phi(x);
        if (fabs(next-x)<eps) {
            return next;
        }
        x=next;
    }
    return NAN;
}

// Для №13 проверяем сходимость на [0.5, 0.6]: f меняет знак,
// |f|<0.08, f'>1, 0<f''<5. Стартуем справа, с x=0.6.
// №14: на [1, pi/2] |f|<1.6, |f''|<3.7.
// На [pi/2, 2] |f|<3, |f''|<2.3. Везде f'>=3.
// Для №15 |f|<1, |f''|<=0.25, |f'|>=0.75 на [1, 2].
// Во всех случаях |f*f''|<(f')².
double newton(Func f, Func df, double x, int *steps) {
    for (*steps=1; *steps<=100; (*steps)++) {
        double slope=df(x);
        if (slope==0) {
            return NAN;
        }
        double next=x-f(x)/slope;
        if (fabs(next-x)<eps) {
            return next;
        }
        x=next;
    }
    return NAN;
}

void print_row(int n, const char *method, double x, double ref, double error, int steps) {
    if (!isfinite(x)) {
        printf("%d %s: no convergence\n", n, method);
        return;
    }
    printf("%2d  %-10s  %.16f  %.4f  %.3e  %d\n", n, method, x, ref, error, steps);
}

// По теореме Лагранжа ошибка не больше |f(x)|/m, где |f'|>=m.
void solve(int n, Func f, Func df, Func phi, double a, double b, double ref, double m) {
    int steps;
    double mid=(a+b)/2;
    double x=bisect(f, a, b, &steps);
    print_row(n, "Bisection", x, ref, fabs(f(x))/m, steps);

    x=iterate(phi, mid, &steps);
    print_row(n, "Iteration", x, ref, fabs(f(x))/m, steps);

    x=newton(f, df, mid, &steps);
    print_row(n, "Newton", x, ref, fabs(f(x))/m, steps);
}

int main(void) {
    printf("eps=%g\n", eps);
    puts("No  Method      Root                Table   Error est  Steps");
    solve(13, f13, df13, phi13, 0.2, 1, 0.5472, 0.4);
    solve(14, f14, df14, phi14, 1, 2, 1.0769, 3);
    solve(15, f15, df15, phi15, 1, 2, 1.2388, 0.75);
    return 0;
}
