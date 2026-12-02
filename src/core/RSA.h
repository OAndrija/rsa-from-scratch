#ifndef VAJA1_RSA_H
#define VAJA1_RSA_H

#include "LCG.h"

#include <fstream>

// Dva RSA kljuca, javni (e,n) in privatni (d,n)
struct RSAKeys {
    BigInt e, d, n;
};

RSAKeys generate_keys(LCG& lcg, int bits, bool useMillerRabin, unsigned long long s);

bool save_keys(const RSAKeys& keys);
bool load_key(const std::string& filename, BigInt& e, BigInt& n);

bool encrypt_file(const std::string& inputName, const std::string& outputName, const BigInt& e, const BigInt& n);
bool decrypt_file(const std::string& inputName, const std::string& outputName, const BigInt& d, const BigInt& n);

#endif //VAJA1_RSA_H
