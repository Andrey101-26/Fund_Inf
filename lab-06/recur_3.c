// Для показа в GDB оставляем n неизменным.
int end(int n) {
    if (n==1) {
        return 0;
    }
    return end(n);
}

int main(void) {
    end(5);
    return 0;
}