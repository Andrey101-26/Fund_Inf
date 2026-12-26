// Задание 27. Округлить вещественное число до ближайшего целого
// побитовыми операциями над его машинным представлением.

#include <stdio.h>
#include <string.h>
#include <stdint.h>

// Округление половин от нуля
float round_bits(float x) {
    uint32_t bits;
    memcpy(&bits, &x, sizeof x);

    int exp=(int)((bits>>23)&255u)-127;

    if (exp<-1) {
        return 0.0f;
    }
    if (exp==-1) {
        return (bits>>31) ? -1.0f : 1.0f;
    }
    if (exp>=23) {
        return x;
    }

    int count=23-exp;
    uint32_t half=(bits>>(count-1))&1u;
    bits=(bits>>count)<<count;

    if (half==1) {
        bits+=1u<<count;
    }

    memcpy(&x, &bits, sizeof x);
    return x;
}

int main(void) {
    float x;

    if (scanf("%f", &x)!=1) {
        return 1;
    }

    printf("%.0f\n", round_bits(x));
    return 0;
}
