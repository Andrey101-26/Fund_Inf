// Задание 13. Проверить, является ли двоичная запись неотрицательного числа палиндромом.

#include <stdio.h>

int palindrome(int n) {
    int x=n;
    int rev=0;

    while (x>0) {
        rev=(rev<<1)|(x&1);
        x>>=1;
    }

    return n==rev;
}

int main(void) {
    int n;

    if (scanf("%d", &n)!=1 || n<0) {
        return 1;
    }

    puts(palindrome(n) ? "Yes" : "No");
    return 0;
}
