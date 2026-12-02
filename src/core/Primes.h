#ifndef VAJA1_PRIMES_H
#define VAJA1_PRIMES_H
#include "LCG.h"
#include "MathUtils.h"

BigInt naive_generate(LCG &lcg, const BigInt& x, const BigInt& y);
bool naive_test(const BigInt& p);

bool miller_rabin_test(LCG &lcg, const BigInt& p, unsigned long long s);
BigInt miller_rabin_generate(LCG &lcg, const BigInt& min, const BigInt& max, unsigned long long s);

BigInt generate_prime(LCG& lcg, int bits, bool useMillerRabin, unsigned long long s);

#endif //VAJA1_PRIMES_H
