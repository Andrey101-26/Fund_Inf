// Задание 13. Проверить, является ли двоичная запись неотрицательного числа палиндромом.

#include <stdio.h>

// Возвращает 1 для палиндрома и 0 в остальных случаях.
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
