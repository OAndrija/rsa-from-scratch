//
// Created by andrija on 10/27/26.
//

#ifndef VAJA1_MATHUTILS_H
#define VAJA1_MATHUTILS_H

#include <vector>

#include "BigInt.h"

BigInt min_from_bits(int bits);
BigInt max_from_bits(int bits);

BigInt mod(const BigInt& a, const BigInt& n);
int log2_down(BigInt n);
int log2_up(const BigInt& n);

void extended_euclid(const BigInt& a, const BigInt& b, BigInt& d, BigInt& x, BigInt& y);
std::vector<BigInt> modular_linear_equation_solver(const BigInt& a, const BigInt& b, const BigInt& n);
BigInt modular_exponentiation(const BigInt& a, const BigInt& b, const BigInt& n);

#endif //VAJA1_MATHUTILS_H
