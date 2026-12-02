#ifndef VAJA1_LCG_H
#define VAJA1_LCG_H
#include "BigInt.h"

class LCG {
private:
    unsigned long long R;

    static constexpr unsigned long long m = (1ULL << 32);
    static constexpr unsigned long long a = 69069;
    static constexpr unsigned long long b = 1;

public:
    LCG(unsigned long long R0 = 0) { R = R0; }

    unsigned long long next() {
        R = (a * R + b) % m;
        return R;
    }

    unsigned long long random(unsigned long long x, unsigned long long y) {
        return x + next() % (y - x + 1);
    }

    BigInt random(const BigInt& x, const BigInt& y) {
        BigInt range = y - x + 1;
        int bits = static_cast<int>(msb(range)) + 1;
        int parts = bits / 32 + 1;

        BigInt r = 0;
        for (int i = 0; i < parts; i++) {
            r = (r << 32) | next();
        }

        return x + r % range;
    }
};

#endif //VAJA1_LCG_H
