#ifndef VAJA2_BIGINT_H
#define VAJA2_BIGINT_H

// https://www.boost.org/doc/libs/1_71_0/libs/multiprecision/doc/html/boost_multiprecision/tut/ints/cpp_int.html
// cpp_int je predznaceno celo stevilo poljubne velikosti
// Knjiznica je samo iz headerjev, zato je ni treba posebej linkati
#include <boost/multiprecision/cpp_int.hpp>

using BigInt = boost::multiprecision::cpp_int;

#endif //VAJA2_BIGINT_H
