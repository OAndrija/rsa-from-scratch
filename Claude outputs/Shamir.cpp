#include "Shamir.h"

#include <stdexcept>

// Koeficienti polinoma f(x) = a0 + a1*x + ... + a(k-1)*x^(k-1)
// a0 je skrivnost S, ostali so nakljucni in nenicelni iz [1, 2^32 - 1]
std::vector<BigInt> generate_coefficients(LCG& lcg, const BigInt& S, int k) {
    std::vector<BigInt> a(k);
    a[0] = S;

    for (int i = 1; i <= k - 1; i++) {
        a[i] = lcg.random(1, (1ULL << 32) - 1);
    }

    return a;
}

// Izracun f(x) s Hornerjevim postopkom
// f(x) = a0 + x*(a1 + x*(a2 + ... + x*a(k-1)))
// Zacnemo pri najvisjem koeficientu, tako rabimo samo k-1 mnozenj in nobene potence
BigInt evaluate_polynomial(const std::vector<BigInt>& a, unsigned long long x) {
    BigInt fx = 0;

    for (int i = static_cast<int>(a.size()) - 1; i >= 0; i--) {
        fx = fx * x + a[i];
    }

    return fx;
}

// Za vsakega zaupnika x = 1..n izracunamo delez <x, f(x)>
std::vector<Share> make_shares(const std::vector<BigInt>& a, int n) {
    std::vector<Share> D;
    D.reserve(n);

    for (unsigned long long x = 1; x <= static_cast<unsigned long long>(n); x++) {
        D.push_back({x, evaluate_polynomial(a, x)});
    }

    return D;
}

// RAZBIJ(S, k, n) iz izpisa 1
std::vector<Share> split_secret(LCG& lcg, const BigInt& S, int k, int n) {
    if (k < 1 || n < k) {
        throw std::invalid_argument("Veljati mora 1 <= k <= n");
    }

    std::vector<BigInt> a = generate_coefficients(lcg, S, k);
    return make_shares(a, n);
}

// REKONSTRUIRAJ_ROBUST(D, k) iz izpisa 3
// Lagrangeova interpolacija v tocki 0, f(0) = sum_j y_j * prod_{i != j} x_i / (x_i - x_j)
// Da ne delimo z ostankom, vse ulomke postavimo na skupni imenovalec downGlobal
// in delimo samo enkrat, cisto na koncu
BigInt reconstruct_robust(const std::vector<Share>& D) {
    const size_t k = D.size();

    // downGlobal = produkt vseh imenovalcev, prod_j prod_{i != j} (x_i - x_j)
    BigInt downGlobal = 1;
    for (size_t j = 0; j < k; j++) {
        for (size_t i = 0; i < k; i++) {
            if (i == j) continue;
            // x je unsigned, zato razliko izracunamo v BigInt, sicer bi pri x_i < x_j dobili overflow
            downGlobal *= BigInt(D[i].x) - BigInt(D[j].x);
        }
    }

    if (downGlobal == 0) {
        throw std::invalid_argument("Delezi morajo imeti razlicne x");
    }

    BigInt S = 0;

    for (size_t j = 0; j < k; j++) {
        BigInt up = 1;          // stevec j-tega ulomka, prod_{i != j} x_i
        BigInt downLocal = 1;   // imenovalec j-tega ulomka, prod_{i != j} (x_i - x_j)

        for (size_t i = 0; i < k; i++) {
            if (i == j) continue;
            up *= D[i].x;
            downLocal *= BigInt(D[i].x) - BigInt(D[j].x);
        }

        // downGlobal / downLocal je vedno celo stevilo, ker je downLocal eden izmed faktorjev downGlobal
        // S tem ulomek y_j * up / downLocal razsirimo na skupni imenovalec downGlobal
        S += D[j].y * up * (downGlobal / downLocal);
    }

    // Edino pravo deljenje, rezultat je celo stevilo, ce so delezi pravilni
    S /= downGlobal;

    return S;
}
