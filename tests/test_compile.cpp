// Compile-level checks, linked together with odr_second_tu.cpp:
//  * the header is self-contained (it is the first include here),
//  * it can be included from several translation units without duplicate symbols,
//  * BHIM_NO_GLOBAL_NAMES keeps the global namespace clean,
//  * nothing clashes with `using namespace std;` (abs, to_string, swap, pow, gcd...).
#define BHIM_NO_GLOBAL_NAMES
#include "../BhimInteger.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <string>
#include <type_traits>

using namespace std;

int fromSecondTranslationUnit();

// Without the global names, BhimInteger must not be visible unqualified.
struct BhimInteger {};
static_assert(!std::is_same<BhimInteger, bhim::BhimInteger>::value, "global names leaked");

// Implicit conversions that must NOT compile.
static_assert(!std::is_convertible<double, bhim::BhimInteger>::value, "double should not convert");
static_assert(!std::is_convertible<bool, bhim::BhimInteger>::value, "bool should not convert");
static_assert(!std::is_convertible<bhim::BhimInteger, int>::value, "no implicit narrowing out");
static_assert(!std::is_convertible<bhim::BhimInteger, bool>::value, "operator bool is explicit");
static_assert(std::is_nothrow_move_constructible<bhim::BhimInteger>::value, "cheap moves");

int main() {
    using namespace bhim::literals;
    bhim::BhimInteger x(-42), y("1000000000000000000000");
    const bhim::BhimInteger cx = x;  // const objects work with every operator
    int failures = 0;
    failures += abs(x) != 42;                      // ADL finds bhim::abs, not std::abs
    failures += to_string(cx) != "-42";            // ADL finds bhim::to_string
    failures += abs(-3) != 3;                      // std::abs still fine
    failures += to_string(7) != "7";               // std::to_string still fine
    failures += std::pow(2.0, 3.0) != 8.0;
    swap(x, y);                                    // bhim::swap via ADL
    failures += x != y * 0 + bhim::BhimInteger("1000000000000000000000");
    failures += bhim::gcdBhim(cx, 6) != 6;
    failures += (cx + 1) * (2 - cx) / (cx % 5 + 10) != -225;
    failures += 99999999999999999999_bhim + 1 != bhim::powBhim(10, 20);
    failures += fromSecondTranslationUnit() != 120;
    std::cout << (failures ? "compile checks FAILED\n" : "compile checks passed\n");
    return failures;
}
