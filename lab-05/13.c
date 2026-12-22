// Задание 13. Проверить, является ли двоичная запись неотрицательного числа палиндромом.

#include <stdio.h>

// Сравнение числа с его битами в обратном порядке
int is_binary_palindrome(int num) {
    int rest = num;
    int reversed = 0;

    while (rest > 0) {
        reversed = reversed * 2 + rest % 2;
        rest /= 2;
    }

    return num == reversed;
}

int main(void) {
    int num;

    if (scanf("%d", &num) != 1 || num < 0) {
        return 1;
    }

    puts(is_binary_palindrome(num) ? "Yes" : "No");
    return 0;
}
