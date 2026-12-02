#include "MathUtils.h"

// Najmanjse n bitno stevilo
// Za 5 bitov -> 10000
BigInt min_from_bits(int bits) {
    return BigInt(1) << (bits - 1);
}

// Najvecje n bitno stevilo
// Za 5 bitov -> 100000 - 1 = 11111
BigInt max_from_bits(int bits) {
    return (BigInt(1) << bits) - 1;
}

BigInt mod(const BigInt& a, const BigInt& n) {
    BigInt reminder = a % n;

    if (reminder < 0) {
        reminder += n;
    }

    return reminder;
}

// https://algomaster.io/learn/dsa/logarithms
// Steje, kolikokrat n delimo z 2, pre da pride do 1
int log2_down(BigInt n) {
    int result = 0;

    while (n > 1) {
        n /= 2;
        result++;
    }

    return result;
}

// https://stackoverflow.com/questions/3272424/compute-fast-log-base-2-ceiling/51351885#51351885
int log2_up(const BigInt& n) {
    if (n <= 1) {
        return 0;
    }

    // (n-1) zagotljava da se potence stevila dva obravnavajo pravilo
    return log2_down(n - 1) + 1;
}

// Razsirjeni Evklidov algoritam
// Posice stevilo d, ki je gcd(a, b) ter x in y, za katere velja d = a*b + b*y
void extended_euclid(const BigInt& a, const BigInt& b, BigInt& d, BigInt& x, BigInt& y) {
    if (b == 0) {
        d = a;
        x = 1;
        y = 0;
    } else {
        BigInt n_d, n_x, n_y;

        extended_euclid(b, mod(a, b), n_d, n_x, n_y);

        d = n_d;
        x = n_y;
        y = n_x - (a / b) * n_y;
    }
}

// Izracun modulske linearne enacbe a*x kongrurentno b mod n
// Pri racunanju multiplikativnega inverza, ko je b = 1 in gcd(a, n) = 1, obstaja natanko ena resitev modula n
std::vector<BigInt> modular_linear_equation_solver(const BigInt& a, const BigInt& b, const BigInt& n) {
    BigInt d, x, y;

    extended_euclid(a, n, d, x, y);

    if (b % d != 0) {
        return {};
    }

    BigInt x0 = mod(x * (b / d), n);
    std::vector<BigInt> solutions;

    for (BigInt i = 0; i < d; i++) {
        BigInt solution = mod(x0 + i * (n / d), n);
        solutions.push_back(solution);
    }

    return solutions;
}

BigInt modular_exponentiation(const BigInt& a, const BigInt& b, const BigInt& n) {
    BigInt d = 1;
    int j = 0;
    BigInt temp = b;

    // Iscemo indeks MSB stevila b
    while (temp > 1) {
        temp = temp >> 1;
        j++;
    }

    for (int i = j; i >= 0; i--) {
        d = ( d * d ) % n;
        if (bit_test(b, i)) { // Ce je i-ti bit stevila b = 1, d = d * a % n
            d = (d * a) % n;
        }
    }

    return d;
}