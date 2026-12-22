// Задание 27. Округлить вещественное число до ближайшего целого
// побитовыми операциями над его машинным представлением.

#include <stdio.h>
#include <string.h>

// Округляет число. Ровно половину округляет от нуля.
float round_by_bits(float num) {
    unsigned int bits;
    memcpy(&bits, &num, sizeof num);

    int exp = (int)((bits >> 23) & 255u) - 127;

    if (exp < -1) {
        return 0.0f;
    }
    if (exp == -1) {
        return (bits >> 31) ? -1.0f : 1.0f;
    }
    if (exp >= 23) {
        return num;
    }

    int count = 23 - exp;
    unsigned int half = (bits >> (count - 1)) & 1u;
    bits = (bits >> count) << count;

    if (half == 1) {
        bits += 1u << count;
    }

    memcpy(&num, &bits, sizeof num);
    return num;
}

int main(void) {
    float num;

    if (scanf("%f", &num) != 1) {
        return 1;
    }

    printf("%.0f\n", round_by_bits(num));
    return 0;
}
