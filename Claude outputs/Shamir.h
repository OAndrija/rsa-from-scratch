#ifndef VAJA2_SHAMIR_H
#define VAJA2_SHAMIR_H

#include "BigInt.h"
#include "LCG.h"

#include <vector>

// En delez skrivnosti, par <x, f(x)>
// x je zaporedna stevilka zaupnika (1..n), zato je dovolj navadno stevilo
// y = f(x) pa je lahko zelo velik, zato je BigInt
struct Share {
    unsigned long long x;
    BigInt y;
};

// Izpis 1, razdeljen na dva dela, da lahko koeficiente podamo tudi rocno (npr. primer iz navodil)
std::vector<BigInt> generate_coefficients(LCG& lcg, const BigInt& S, int k);
BigInt evaluate_polynomial(const std::vector<BigInt>& a, unsigned long long x);
std::vector<Share> make_shares(const std::vector<BigInt>& a, int n);

// Izpis 1, RAZBIJ(S, k, n)
std::vector<Share> split_secret(LCG& lcg, const BigInt& S, int k, int n);

// Izpis 3, REKONSTRUIRAJ_ROBUST(D, k), k je kar velikost D
BigInt reconstruct_robust(const std::vector<Share>& D);

#endif //VAJA2_SHAMIR_H
