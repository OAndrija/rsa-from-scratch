// Korak 1: preverimo jedro na primeru iz navodil in na nakljucnih skrivnostih
#include "core/Shamir.h"

#include <iostream>

int main() {
    // Primer 1.1 iz navodil: S = 1234, k = 3, n = 6, a1 = 166, a2 = 94
    std::vector<BigInt> a = {1234, 166, 94};
    std::vector<Share> D = make_shares(a, 6);

    std::cout << "Delezi iz navodil:\n";
    for (const Share& s : D) {
        std::cout << "  <" << s.x << ", " << s.y << ">\n";
    }

    // Delezi 2, 4 in 5 (indeksi 1, 3, 4)
    std::vector<Share> chosen = {D[1], D[3], D[4]};
    std::cout << "Rekonstrukcija iz D2, D4, D5: " << reconstruct_robust(chosen) << "\n";

    // Nakljucni test z LCG: velika skrivnost, vsaka k-terica mora vrniti S
    LCG lcg;
    BigInt S("123456789012345678901234567890123456789");
    int k = 4, n = 7, errors = 0, tested = 0;
    std::vector<Share> shares = split_secret(lcg, S, k, n);

    // Gremo cez vse kombinacije k izmed n z bitno masko
    for (int mask = 0; mask < (1 << n); mask++) {
        if (__builtin_popcount(mask) != k) continue;
        std::vector<Share> subset;
        for (int i = 0; i < n; i++) {
            if (mask & (1 << i)) subset.push_back(shares[i]);
        }
        tested++;
        if (reconstruct_robust(subset) != S) errors++;
    }

    std::cout << "Velika skrivnost, k=" << k << ", n=" << n << ": "
              << tested << " kombinacij, napak: " << errors << "\n";

    // k-1 delezev ne sme zadostovati
    std::vector<Share> tooFew(shares.begin(), shares.begin() + (k - 1));
    std::cout << "Samo k-1 delezev vrne: " << reconstruct_robust(tooFew)
              << (reconstruct_robust(tooFew) == S ? " (NAPAKA)" : " (pravilno, ni S)") << "\n";

    return errors == 0 ? 0 : 1;
}
