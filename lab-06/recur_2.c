int rec_b(int n);

// Функции вызывают друг друга, пока n не станет нулём.
int rec_a(int n) {
    if (n==0) {
        return 0;
    }
    return rec_b(n-1);
}

int rec_b(int n) {
    if (n==0) {
        return 0;
    }
    return rec_a(n-1);
}

int main(void) {
    rec_a(5);
    return 0;
}