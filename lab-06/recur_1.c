// Прямая рекурсия. Остановиться на единице.
int rec(int n) {
    if (n==1) {
        return 0;
    }
    return rec(n-1);
}

int main(void) {
    rec(5);
    return 0;
}