// BhimInteger v2 test suite. Self-contained (no framework), C++11 compatible.
//   make test            or
//   c++ -std=c++11 -I.. test_main.cpp -o test_main && ./test_main
#include "../BhimInteger.h"

#include <climits>
#include <cstdint>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

/* ----------------------------- tiny test harness ----------------------------- */

static int g_checks = 0, g_failures = 0;
static const char* g_section = "";

#define SECTION(name) g_section = name

#define CHECK(cond)                                                                    \
    do {                                                                               \
        ++g_checks;                                                                    \
        if (!(cond)) {                                                                 \
            ++g_failures;                                                              \
            std::cerr << "FAIL [" << g_section << "] " << __FILE__ << ":" << __LINE__ \
                      << ": " #cond "\n";                                              \
        }                                                                              \
    } while (0)

#define CHECK_EQ(actual, expected)                                                       \
    do {                                                                                 \
        ++g_checks;                                                                      \
        std::ostringstream a_, e_;                                                       \
        a_ << (actual);                                                                  \
        e_ << (expected);                                                                \
        if (a_.str() != e_.str()) {                                                      \
            ++g_failures;                                                                \
            std::cerr << "FAIL [" << g_section << "] " << __FILE__ << ":" << __LINE__   \
                      << ": " #actual "\n    got:      " << a_.str().substr(0, 200)     \
                      << "\n    expected: " << e_.str().substr(0, 200) << "\n";        \
        }                                                                                \
    } while (0)

#define CHECK_THROWS(expr, ExType)                                                     \
    do {                                                                               \
        ++g_checks;                                                                    \
        bool caught_ = false;                                                          \
        try { (void)(expr); } catch (const ExType&) { caught_ = true; } catch (...) {} \
        if (!caught_) {                                                                \
            ++g_failures;                                                              \
            std::cerr << "FAIL [" << g_section << "] " << __FILE__ << ":" << __LINE__ \
                      << ": expected " #ExType " from " #expr "\n";                   \
        }                                                                              \
    } while (0)

#define CHECK_NOTHROW(expr)                                                            \
    do {                                                                               \
        ++g_checks;                                                                    \
        try { (void)(expr); } catch (const std::exception& ex_) {                      \
            ++g_failures;                                                              \
            std::cerr << "FAIL [" << g_section << "] " << __FILE__ << ":" << __LINE__ \
                      << ": unexpected exception from " #expr ": " << ex_.what() << "\n"; \
        }                                                                              \
    } while (0)

typedef BhimInteger B;

static std::mt19937_64 rng(20261225);

// Uniform-ish index in [0, n), safe where size_t is 32 bits.
static std::size_t rnd(std::size_t n) { return static_cast<std::size_t>(rng() % n); }

static std::string randomDigits(std::size_t n) {
    std::string s;
    s.push_back(static_cast<char>('1' + rng() % 9));
    for (std::size_t i = 1; i < n; ++i) s.push_back(static_cast<char>('0' + rng() % 10));
    return s;
}

static B randomBig(std::size_t maxDigits, bool allowNegative = true) {
    std::size_t n = 1 + rnd(maxDigits);
    std::string s = randomDigits(n);
    // Sometimes produce limb patterns that stress carries/borrows.
    switch (rng() % 6) {
        case 0: s.assign(n, '9'); break;
        case 1: s = "1" + std::string(n - 1, '0'); break;
        default: break;
    }
    B x(s);
    if (allowNegative && (rng() & 1)) x.negate();
    return x;
}

static std::string pow10s(std::size_t k) { return "1" + std::string(k, '0'); }

/* ------------------------------ __int128 oracle ------------------------------ */

#ifdef __SIZEOF_INT128__
__extension__ typedef __int128 i128;
__extension__ typedef unsigned __int128 u128;
static std::string i128ToString(i128 v) {
    if (v == 0) return "0";
    bool neg = v < 0;
    u128 m = neg ? static_cast<u128>(0) - static_cast<u128>(v) : static_cast<u128>(v);
    std::string s;
    while (m) { s.push_back(static_cast<char>('0' + static_cast<int>(m % 10))); m /= 10; }
    if (neg) s.push_back('-');
    return std::string(s.rbegin(), s.rend());
}
static long long randomI64() {
    // Mix of tiny values, limb-boundary values and full-width values.
    static const long long special[] = {0, 1, -1, 2, -2, 9, 10, 999999999, 1000000000, -1000000000,
                                        999999999999999999LL, 1000000000000000000LL, LLONG_MAX, LLONG_MIN,
                                        LLONG_MIN + 1, INT_MAX, INT_MIN};
    switch (rng() % 4) {
        case 0: return special[rng() % (sizeof special / sizeof special[0])];
        case 1: return static_cast<long long>(rng() % 2000) - 1000;
        case 2: return static_cast<long long>(rng() >> (rng() % 63));
        default: return static_cast<long long>(rng());
    }
}
#endif

/* ===================================== tests ===================================== */

static void testConstruction() {
    SECTION("construction");
    CHECK_EQ(B(), "0");
    CHECK_EQ(B(0), "0");
    CHECK_EQ(B(123), "123");
    CHECK_EQ(B(-321), "-321");
    CHECK_EQ(B(INT_MIN), "-2147483648");
    CHECK_EQ(B(LLONG_MIN), "-9223372036854775808");
    CHECK_EQ(B(LLONG_MAX), "9223372036854775807");
    CHECK_EQ(B(ULLONG_MAX), "18446744073709551615");
    CHECK_EQ(B(5L), "5");
    CHECK_EQ(B(5UL), "5");
    CHECK_EQ(B(5u), "5");
    CHECK_EQ(B(static_cast<short>(-7)), "-7");
    CHECK_EQ(B(static_cast<unsigned char>(200)), "200");
    CHECK_EQ(B(static_cast<signed char>(-128)), "-128");
    CHECK_EQ(B(1000000000), "1000000000");
    CHECK_EQ(B(999999999), "999999999");
    CHECK_EQ(B(1234567898765432LL), "1234567898765432");
    B copy(B(-42));
    CHECK_EQ(copy, "-42");
    B moved(std::move(copy));
    CHECK_EQ(moved, "-42");
    B assigned;
    assigned = 77;
    CHECK_EQ(assigned, "77");
    assigned = "-88";
    CHECK_EQ(assigned, "-88");
}

static void testParsing() {
    SECTION("parsing");
    CHECK_EQ(B("0"), "0");
    CHECK_EQ(B("-0"), "0");
    CHECK_EQ(B("+0"), "0");
    CHECK_EQ(B("0000"), "0");
    CHECK_EQ(B("-0000"), "0");
    CHECK_EQ(B("007"), "7");
    CHECK_EQ(B("-007"), "-7");
    CHECK_EQ(B("+42"), "42");
    CHECK_EQ(B("000000000000000000001"), "1");
    CHECK_EQ(B("-000000000100000000000"), "-100000000000");
    CHECK(!B("-0").isNegative());
    CHECK(B("-0") == B(0));
    CHECK(B("007") == B(7));
    CHECK_EQ(B(std::string("7832467326423873423435")), "7832467326423873423435");

    const char* bad[] = {"", "-", "+", "--1", "+-1", "1-", "12a", "a12", " 1", "1 ", "1 2",
                         "0x10", "1e5", "1.0", "1,000", "\t5", "\xD9\xA3"};
    for (std::size_t i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        CHECK_THROWS(B(bad[i]), std::invalid_argument);
        CHECK(!B::isValid(bad[i]));
    }
    CHECK_THROWS(B(static_cast<const char*>(nullptr)), std::invalid_argument);
    CHECK_THROWS(B(std::string("1\0" "2", 3)), std::invalid_argument);  // embedded NUL
    CHECK(B::isValid("-00123"));
    CHECK(B::isInputCorrect("123"));  // v1 name

    B out(5);
    CHECK(!B::tryParse("nope", out));
    CHECK_EQ(out, 5);
    CHECK(B::tryParse("-99", out));
    CHECK_EQ(out, -99);

    // Round-trips across every length around the 9-digit limb boundary.
    for (std::size_t n = 1; n <= 60; ++n) {
        std::string s = randomDigits(n);
        CHECK_EQ(B(s).toString(), s);
        CHECK_EQ(B("-" + s).toString(), "-" + s);
        CHECK_EQ(B(pow10s(n)).toString(), pow10s(n));
        CHECK_EQ(B(std::string(n, '9')).toString(), std::string(n, '9'));
        CHECK_EQ(B(pow10s(n)).digitCount(), n + 1);
    }
    CHECK_EQ(B(0).digitCount(), 1u);
    CHECK_EQ(B(-12345).digitCount(), 5u);

    const std::string huge = randomDigits(100000);
    CHECK(B(huge).toString() == huge);
    CHECK(to_string(B(huge)) == huge);
}

static void testComparison() {
    SECTION("comparison");
    const B vals[] = {B("-100000000000000000000"), B(-1000000000), B(-999999999), B(-2), B(-1), B(0),
                      B(1), B(2), B(999999999), B(1000000000), B("100000000000000000000")};
    const int n = sizeof vals / sizeof vals[0];
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            CHECK((vals[i] < vals[j]) == (i < j));
            CHECK((vals[i] <= vals[j]) == (i <= j));
            CHECK((vals[i] > vals[j]) == (i > j));
            CHECK((vals[i] >= vals[j]) == (i >= j));
            CHECK((vals[i] == vals[j]) == (i == j));
            CHECK((vals[i] != vals[j]) == (i != j));
            CHECK(B::compare(vals[i], vals[j]) == (i < j ? -1 : (i > j ? 1 : 0)));
        }
    // Mixed with built-in integers and strings, both orders.
    B x(5);
    CHECK(x == 5);
    CHECK(5 == x);
    CHECK(x != 6);
    CHECK(x < 6LL);
    CHECK(4u < x);
    CHECK(x == "5");
    CHECK(x == "+0005");
    CHECK(B(0) == 0);
    CHECK(B("-0") == 0);
    CHECK(maxBhim(5, 5) == 5);  // v1 crashed here
    CHECK(minBhim(5, 5) == 5);
    CHECK_EQ(maxBhim(-3, 2), 2);
    CHECK_EQ(minBhim(-3, 2), -3);
    CHECK_EQ(maxBhim(B("-10"), B("-9")), -9);
}

static void testAddSub() {
    SECTION("add/sub");
    CHECK_EQ(B(999999999) + 1, "1000000000");
    CHECK_EQ(B("999999999999999999") + 1, "1000000000000000000");
    CHECK_EQ(B("1000000000000000000") - 1, "999999999999999999");
    CHECK_EQ(B(0) - 1, "-1");
    CHECK_EQ(B(-5) + 5, "0");
    CHECK_EQ(B(-5) - -5, "0");
    CHECK_EQ(B(-5) - 3, "-8");
    CHECK_EQ(B(5) - 8, "-3");
    CHECK_EQ(B(-5) + 8, "3");
    CHECK_EQ(B(-5) + -8, "-13");
    CHECK_EQ(B(5) - -8, "13");
    CHECK_EQ(B("10") - B("010"), "0");  // v1 produced "-"
    CHECK_EQ(B(3) + B("-0"), "3");
    CHECK_EQ(B("-1000000000000000000000") + B("999999999999999999999"), "-1");
    CHECK_EQ(B("1000000000000000000000") + B("-999999999999999999999"), "1");
    CHECK(!(B(-5) + 5).isNegative());
    CHECK(!(B(7) - 7).isNegative());

    // Aliasing.
    B a("123456789123456789123456789");
    a += a;
    CHECK_EQ(a, "246913578246913578246913578");
    a -= a;
    CHECK_EQ(a, "0");
    B c(-7);
    c += c;
    CHECK_EQ(c, "-14");

    // Mixed types and temporaries (v1 could not compile these).
    const B k(10);
    CHECK_EQ(k + 5, "15");
    CHECK_EQ(5 + k, "15");
    CHECK_EQ(k - 15, "-5");
    CHECK_EQ(15 - k, "5");
    CHECK_EQ(k + 10000000000LL, "10000000010");
    CHECK_EQ(k + ULLONG_MAX, "18446744073709551625");
    CHECK_EQ((k + k) + (k - 3), "27");
    CHECK_EQ(k + "1000000000000000000000", "1000000000000000000010");
    CHECK_EQ(-k, "-10");
    CHECK_EQ(+k, "10");
    CHECK_EQ(-B(0), "0");
    CHECK(!(-B(0)).isNegative());

    // Properties on random big values.
    for (int i = 0; i < 2000; ++i) {
        B x = randomBig(80), y = randomBig(80), z = randomBig(80);
        CHECK((x + y) - y == x);
        CHECK(x + y == y + x);
        CHECK((x + y) + z == x + (y + z));
        CHECK(x - y == -(y - x));
        CHECK(x + (-x) == 0);
        B t = x;
        t += y;
        t -= y;
        CHECK(t == x);
    }
}

static void testIncDec() {
    SECTION("inc/dec");
    B x(999999999);
    CHECK_EQ(++x, "1000000000");
    CHECK_EQ(--x, "999999999");
    B z(0);
    CHECK_EQ(--z, "-1");
    CHECK_EQ(++z, "0");
    CHECK(!z.isNegative());
    CHECK_EQ(++z, "1");
    B y(-1000000000);
    CHECK_EQ(++y, "-999999999");
    CHECK_EQ(--y, "-1000000000");
    B p(5);
    CHECK_EQ(p++, "5");
    CHECK_EQ(p, "6");
    CHECK_EQ(p--, "6");
    CHECK_EQ(p, "5");
    ++(++p);  // returns a reference now
    CHECK_EQ(p, "7");
    B big("1000000000000000000000000000");
    --big;
    CHECK_EQ(big, "999999999999999999999999999");
    ++big;
    CHECK_EQ(big, "1000000000000000000000000000");
    for (int i = -50; i < 50; ++i) {
        B v(i);
        ++v;
        CHECK_EQ(v, i + 1);
        --v;
        --v;
        CHECK_EQ(v, i - 1);
    }
}

static void testMultiply() {
    SECTION("multiply");
    CHECK_EQ(B(-5) * 3, "-15");   // v1: "(5"
    CHECK_EQ(B(-5) * -3, "15");   // v1: "7-5"
    CHECK_EQ(B(5) * -3, "-15");
    CHECK_EQ(B(-5) * 0, "0");
    CHECK(!(B(-5) * 0).isNegative());
    CHECK_EQ(B(0) * B("123456789123456789"), "0");
    CHECK_EQ(B(999999999) * B(999999999), "999999998000000001");
    CHECK_EQ(B("99999999999999999999") * B("99999999999999999999"), "9999999999999999999800000000000000000001");
    CHECK_EQ(B("12345678901234567890") * B("98765432109876543210"), "1219326311370217952237463801111263526900");
    CHECK_EQ(3 * B(7), "21");

    // Karatsuba vs. schoolbook on raw limbs, sizes around and well above the threshold.
    using namespace bhim::detail;
    for (int iter = 0; iter < 300; ++iter) {
        std::size_t an = 1 + rnd(260), bn = 1 + rnd(260);
        if (iter % 3 == 0) bn = an;  // balanced
        if (iter % 7 == 0) an = an * 4 + 3;  // very unbalanced
        limbs_t a(an), b(bn);
        const int pattern = iter % 4;
        for (std::size_t i = 0; i < an; ++i) a[i] = pattern == 0 ? kBase - 1 : static_cast<limb_t>(rng() % kBase);
        for (std::size_t i = 0; i < bn; ++i) b[i] = pattern == 0 ? kBase - 1 : static_cast<limb_t>(rng() % kBase);
        if (pattern == 1) for (std::size_t i = 0; i < an; i += 2) a[i] = 0;  // sparse limbs
        a.back() = a.back() ? a.back() : 1;
        b.back() = b.back() ? b.back() : 1;
        limbs_t ref(an + bn, 0);
        mulSchoolbook(a.data(), an, b.data(), bn, ref.data());
        trim(ref);
        CHECK(mulAbs(a, b) == ref);
    }

    for (int i = 0; i < 500; ++i) {
        B x = randomBig(400), y = randomBig(400), z = randomBig(50);
        CHECK(x * y == y * x);
        CHECK(x * (y + z) == x * y + x * z);
        CHECK((x * y) * z == x * (y * z));
        if (!y.isZero()) CHECK((x * y) / y == x);
    }

    B s("-123456789");
    s *= s;
    CHECK_EQ(s, "15241578750190521");
}

static void testDivision() {
    SECTION("division");
    CHECK_EQ(B(100) / 3, "33");
    CHECK_EQ(B(-100) / 3, "-33");   // v1: "0"
    CHECK_EQ(B(100) / -3, "-33");   // v1: "0--"
    CHECK_EQ(B(-100) / -3, "33");
    CHECK_EQ(B(100) % 3, "1");
    CHECK_EQ(B(-100) % 3, "-1");
    CHECK_EQ(B(100) % -3, "1");
    CHECK_EQ(B(-100) % -3, "-1");
    CHECK_EQ(B(5) / B(-2), "-2");
    CHECK_EQ(5 / B(-2), "-2");
    CHECK_EQ(B(0) / 7, "0");
    CHECK_EQ(B(6) / 7, "0");
    CHECK_EQ(B(-6) / 7, "0");
    CHECK(!(B(-6) / 7).isNegative());
    CHECK_EQ(B(-6) % 7, "-6");
    CHECK_EQ(B(-14) % 7, "0");
    CHECK(!(B(-14) % 7).isNegative());
    CHECK_EQ(B("100000000000000000000000") / B("100000000000000000000000"), "1");  // v1: "0"
    CHECK_EQ(B("92233720368547758070") / B("9223372036854775807"), "10");
    CHECK_EQ(B("7832467326423873423435") / 123, "63678596149787588808");
    CHECK_THROWS(B(5) / 0, std::domain_error);
    CHECK_THROWS(B(5) % 0, std::domain_error);
    CHECK_THROWS(divModBhim(5, 0), std::domain_error);
    B self(12345);
    self /= self;
    CHECK_EQ(self, 1);
    B selfm(12345);
    selfm %= selfm;
    CHECK_EQ(selfm, 0);

    // Exhaustive small range against built-in semantics.
    for (int a = -60; a <= 60; ++a)
        for (int b = -13; b <= 13; ++b) {
            if (b == 0) continue;
            CHECK_EQ(B(a) / b, a / b);
            CHECK_EQ(B(a) % b, a % b);
            std::pair<B, B> qr = divModBhim(a, b);
            CHECK_EQ(qr.first, a / b);
            CHECK_EQ(qr.second, a % b);
        }

    // Constructed cases: a = q*b + r with known q, r (0 <= r < |b|). Divisor limb patterns
    // chosen to hit Knuth D's qhat correction and add-back paths.
    using bhim::detail::kBase;
    const char* topLimbs[] = {"1", "499999999", "500000000", "500000001", "999999999", "100000000"};
    for (int iter = 0; iter < 3000; ++iter) {
        std::size_t bl = 2 + rnd(12);
        std::string bs = topLimbs[rng() % 6];
        for (std::size_t i = 1; i < bl; ++i) {
            switch (rng() % 4) {
                case 0: bs += "999999999"; break;
                case 1: bs += "000000000"; break;
                case 2: bs += "500000000"; break;
                default: { std::string d = std::to_string(rng() % kBase); bs += std::string(9 - d.size(), '0') + d; }
            }
        }
        B b(bs);
        B q = randomBig(9 * (1 + rnd(14)), false);
        B r;
        switch (rng() % 3) {
            case 0: r = b - 1; break;
            case 1: r = 0; break;
            default: r = B(randomDigits(bs.size() - 1));  // fewer digits => r < b
        }
        B a = q * b + r;
        std::pair<B, B> qr = divModBhim(a, b);
        CHECK(qr.first == q);
        CHECK(qr.second == r);
        if (qr.first != q || qr.second != r) {
            std::cerr << "  a=" << a << "\n  b=" << b << "\n";
            break;
        }
        // Signed variants follow truncation rules.
        CHECK(-a / b == -q && -a % b == -r);
        CHECK(a / -b == -q && a % -b == r);
        CHECK(-a / -b == q && -a % -b == -r);
    }

    // Divide-and-conquer (Burnikel-Ziegler) path vs. Knuth D on raw limbs, including odd sizes
    // (padding), divisors whose top half repeats (the q = B^n - 1 branch) and all-nines limbs.
    {
        using namespace bhim::detail;
        for (int iter = 0; iter < 250; ++iter) {
            const std::size_t bn = kDivThreshold + rnd(400);
            const std::size_t an = bn + kDivThreshold + rnd(900);
            limbs_t a(an), b(bn);
            const int pattern = iter % 5;
            for (std::size_t i = 0; i < an; ++i) a[i] = static_cast<limb_t>(rng() % kBase);
            for (std::size_t i = 0; i < bn; ++i) b[i] = static_cast<limb_t>(rng() % kBase);
            if (pattern == 0) std::fill(b.begin(), b.end(), kBase - 1);
            if (pattern == 1) std::fill(a.begin(), a.end(), kBase - 1);
            if (pattern == 2) for (std::size_t i = 0; i + 1 < bn; ++i) b[i] = 0;
            if (pattern == 3) for (std::size_t i = 0; i < an; ++i) a[i] = b[i % bn];  // repeating blocks
            if (pattern == 4) b.back() = 1 + static_cast<limb_t>(rng() % 3);          // heavy normalisation
            if (a.back() == 0) a.back() = 1;
            if (b.back() == 0) b.back() = 1;
            limbs_t q1, r1, q2, r2;
            divModLarge(a, b, q1, r1);
            divModKnuth(a, b, q2, r2);
            CHECK(q1 == q2);
            CHECK(r1 == r2);
            if (q1 != q2 || r1 != r2) break;
        }
        // Constructed a = q*b + r through the public API at sizes that take the large path.
        for (int iter = 0; iter < 60; ++iter) {
            B b = randomBig(9 * (kDivThreshold + rnd(300)), false) + 1;
            B q = randomBig(9 * (kDivThreshold + rnd(300)));
            B r = randomBig(b.digitCount() - 1, false);
            B a = q * b + (q.isNegative() ? -r : r);
            std::pair<B, B> qr = divModBhim(a, b);
            CHECK(qr.first == q);
            CHECK(qr.second == (q.isNegative() ? -r : r));
        }
    }

    // Random identity: a == (a/b)*b + a%b, |a%b| < |b|, sign(a%b) in {0, sign(a)}.
    for (int i = 0; i < 3000; ++i) {
        B a = randomBig(300), b = randomBig(1 + rnd(150));
        if (b.isZero()) continue;
        std::pair<B, B> qr = divModBhim(a, b);
        CHECK(qr.first * b + qr.second == a);
        CHECK(absBhim(qr.second) < absBhim(b));
        CHECK(qr.second.isZero() || qr.second.sign() == a.sign());
        CHECK(a / b == qr.first);
        CHECK(a % b == qr.second);
    }
}

#ifdef __SIZEOF_INT128__
static void testAgainstInt128() {
    SECTION("fuzz vs __int128");
    for (int i = 0; i < 200000; ++i) {
        const long long x = randomI64(), y = randomI64();
        const i128 a = x, b = y;
        const B A(x), Bv(y);
        CHECK_EQ(A + Bv, i128ToString(a + b));
        CHECK_EQ(A - Bv, i128ToString(a - b));
        CHECK_EQ(A * Bv, i128ToString(a * b));
        if (y != 0) {
            CHECK_EQ(A / Bv, i128ToString(a / b));
            CHECK_EQ(A % Bv, i128ToString(a % b));
        }
        CHECK((A < Bv) == (a < b));
        CHECK((A == Bv) == (a == b));
        CHECK(A.toLongLong() == x);
        if (g_failures > 50) return;
    }
}
#endif

static void testPow() {
    SECTION("pow");
    CHECK_EQ(powBhim(2, 0), 1);
    CHECK_EQ(powBhim(0, 0), 1);
    CHECK_EQ(powBhim(0, 5), 0);
    CHECK_EQ(powBhim(1, B("100000000000000000000000000")), 1);
    CHECK_EQ(powBhim(-1, B("100000000000000000000000000")), 1);
    CHECK_EQ(powBhim(-1, B("100000000000000000000000001")), -1);
    CHECK_EQ(powBhim(-1, -3), -1);
    CHECK_EQ(powBhim(-1, -4), 1);
    CHECK_EQ(powBhim(1, -4), 1);
    CHECK_EQ(powBhim(2, -1), 0);
    CHECK_EQ(powBhim(-7, -2), 0);
    CHECK_THROWS(powBhim(0, -1), std::domain_error);  // v1: 9223372036854775807
    CHECK_EQ(powBhim(2, 100), "1267650600228229401496703205376");
    CHECK_EQ(powBhim(-2, 3), "-8");
    CHECK_EQ(powBhim(-2, 4), "16");
    CHECK_EQ(powBhim(10, 50), pow10s(50));
    CHECK_EQ(powBhim(B(1000000000), 3), pow10s(27));
    CHECK_EQ(powBhim("123456789012", 2), "15241578753153483936144");
    CHECK_EQ(powBhim(B(3), B("00")), 1);  // v1 looped forever on non-normalised exponents
    CHECK_THROWS(powBhim(2, B("100000000000000000000000")), std::overflow_error);
    CHECK_THROWS(powBhim(2, ULLONG_MAX), std::overflow_error);
    CHECK_EQ(powBhim(2, 10000).digitCount(), 3011u);
    for (int i = 0; i < 40; ++i) {
        B base = randomBig(40);
        int e = static_cast<int>(rng() % 30);
        B expected(1);
        for (int k = 0; k < e; ++k) expected *= base;
        CHECK(powBhim(base, e) == expected);
    }
    // v1 static name with every argument combination it used to have overloads for.
    B n3(3), n2(4);
    CHECK_EQ(B::powBhimInteger(n3, n2), 81);
    CHECK_EQ(B::powBhimInteger("3", "4"), 81);
    CHECK_EQ(B::powBhimInteger(3, 4), 81);
    CHECK_EQ(B::powBhimInteger(3LL, 4LL), 81);
    CHECK_EQ(B::powBhimInteger(B(3), 4), 81);
}

static void testPowModGcdSqrt() {
    SECTION("powMod/gcd/lcm/sqrt");
    CHECK_EQ(powModBhim(2, 10, 1000), 24);
    CHECK_EQ(powModBhim(2, 0, 7), 1);
    CHECK_EQ(powModBhim(2, 0, 1), 0);
    CHECK_EQ(powModBhim(-2, 3, 7), 6);   // -8 mod 7
    CHECK_EQ(powModBhim(5, 3, -7), 6);   // modulus sign ignored
    CHECK_EQ(powModBhim(0, 0, 5), 1);
    CHECK_THROWS(powModBhim(2, 3, 0), std::domain_error);
    CHECK_THROWS(powModBhim(2, -3, 5), std::domain_error);
    // Fermat: a^(p-1) = 1 mod p for the Mersenne prime 2^127-1.
    const B p = powBhim(2, 127) - 1;
    CHECK_EQ(powModBhim(3, p - 1, p), 1);
    CHECK_EQ(powModBhim(B("123456789123456789"), p - 1, p), 1);
    for (int i = 0; i < 200; ++i) {
        B b = randomBig(30), m = randomBig(20);
        if (m.isZero()) continue;
        int e = static_cast<int>(rng() % 40);
        B ref = powBhim(b, e) % absBhim(m);
        if (ref.isNegative()) ref += absBhim(m);
        CHECK(powModBhim(b, e, m) == ref);
    }

    CHECK_EQ(gcdBhim(0, 0), 0);
    CHECK_EQ(gcdBhim(0, -5), 5);
    CHECK_EQ(gcdBhim(12, 18), 6);
    CHECK_EQ(gcdBhim(-12, 18), 6);
    CHECK_EQ(gcdBhim(17, 5), 1);
    CHECK_EQ(lcmBhim(4, 6), 12);
    CHECK_EQ(lcmBhim(-4, 6), 12);
    CHECK_EQ(lcmBhim(0, 6), 0);
    for (int i = 0; i < 300; ++i) {
        B a = randomBig(60), b = randomBig(60), c = randomBig(30, false) + 1;
        B g = gcdBhim(a * c, b * c);
        CHECK(g % c == 0);
        if (!g.isZero()) {
            CHECK((a * c) % g == 0 && (b * c) % g == 0);
            CHECK(gcdBhim((a * c) / g, (b * c) / g) == 1);
        }
        if (!a.isZero() && !b.isZero()) CHECK(gcdBhim(a, b) * lcmBhim(a, b) == absBhim(a * b));
    }

    CHECK_EQ(sqrtBhim(0), 0);
    CHECK_EQ(sqrtBhim(1), 1);
    CHECK_EQ(sqrtBhim(2), 1);
    CHECK_EQ(sqrtBhim(3), 1);
    CHECK_EQ(sqrtBhim(4), 2);
    CHECK_EQ(sqrtBhim(99), 9);
    CHECK_EQ(sqrtBhim(100), 10);
    CHECK_EQ(sqrtBhim(pow10s(100)), pow10s(50));
    CHECK_THROWS(sqrtBhim(-1), std::domain_error);
    for (int i = 0; i < 400; ++i) {
        B n = randomBig(500, false);
        B r = sqrtBhim(n);
        CHECK(r * r <= n);
        CHECK((r + 1) * (r + 1) > n);
    }
    for (long long v = 0; v < 2000; ++v) {
        long long r = sqrtBhim(v).toLongLong();
        CHECK(r * r <= v && (r + 1) * (r + 1) > v);
    }
}

static void testFactorial() {
    SECTION("factorial");
    CHECK_EQ(factBhim(0), 1);
    CHECK_EQ(factBhim(1), 1);
    CHECK_EQ(factBhim(5), 120);
    CHECK_EQ(factBhim(20), "2432902008176640000");
    CHECK_EQ(factBhim(25), "15511210043330985984000000");
    CHECK_EQ(factBhim(50), "30414093201713378043612608166064768844377641568960512000000000000");
    CHECK_EQ(factBhim(1000).digitCount(), 2568u);
    CHECK_EQ(factBhim(10000).digitCount(), 35660u);
    CHECK_EQ(factBhim(30000).digitCount(), 121288u);  // overflowed v1's fixed 100000-digit buffer
    CHECK_THROWS(factBhim(-3), std::domain_error);     // v1: returned 1
    CHECK_THROWS(factBhim(B("100000000000000000000")), std::overflow_error);
    CHECK_EQ(factBhim("10"), 3628800);
    CHECK_EQ(B::factBhimInteger(B(6)), 720);
    B f(1);
    for (int i = 1; i <= 300; ++i) {
        f *= i;
        CHECK(factBhim(i) == f);
    }
    CHECK(factBhim(2000) / factBhim(1999) == 2000);
}

static void testDigitUtilities() {
    SECTION("digit utilities");
    CHECK_EQ(revBhim(123), 321);
    CHECK_EQ(revBhim(-123), -321);  // v1 terminated the program
    CHECK_EQ(revBhim(120), 21);     // v1: "021"
    CHECK_EQ(revBhim(-1200), -21);
    CHECK_EQ(revBhim(0), 0);
    CHECK_EQ(revBhim(B("1000000000000000000000")), 1);
    CHECK_EQ(revBhim(B("12345678901234567890")), "9876543210987654321");

    CHECK_EQ(countBhim(B("1666626"), 6), 5u);
    CHECK_EQ(countBhim(-100, 0), 2u);
    CHECK_EQ(countBhim(0, 0), 1u);
    CHECK_EQ(countBhim(123, 7), 0u);
    CHECK_THROWS(countBhim(123, 10), std::invalid_argument);
    CHECK_THROWS(countBhim(123, -1), std::invalid_argument);

    CHECK_EQ(eraseBhim(B("1454474"), 4), 157);
    CHECK_EQ(eraseBhim(555, 5), 0);
    CHECK_EQ(eraseBhim(-50, 5), 0);
    CHECK(!eraseBhim(-50, 5).isNegative());
    CHECK_EQ(eraseBhim(-105, 1), -5);
    CHECK_EQ(eraseBhim(1001, 1), 0);
    CHECK_EQ(eraseBhim(1001, 0), 11);
    CHECK_THROWS(eraseBhim(1, 42), std::invalid_argument);

    CHECK(isPaliBhim(0));
    CHECK(isPaliBhim(7));
    CHECK(isPaliBhim(12321));
    CHECK(isPaliBhim(-12321));
    CHECK(isPaliBhim(1221));
    CHECK(!isPaliBhim(10));
    CHECK(!isPaliBhim(-1231));
    CHECK(isPaliBhim(B("123456789987654321")));

    CHECK_EQ(sortBhim(-321), -123);
    CHECK_EQ(sortBhim(3021), 123);
    CHECK_EQ(sortBhim(3021, true), 3210);
    CHECK_EQ(sortBhim(-3021, true), -3210);
    CHECK_EQ(sortBhim(0), 0);
    CHECK_EQ(sortBhim(1000), 1);

    CHECK_EQ(digitSumBhim(0), 0u);
    CHECK_EQ(digitSumBhim(-999), 27u);
    CHECK_EQ(digitSumBhim(factBhim(100)), 648u);

    // v1 static names.
    CHECK_EQ(B::revBhimInteger(B(-12)), -21);
    CHECK_EQ(B::countBhimInteger(B(1212), 1), 2u);
    CHECK_EQ(B::eraseBhimInteger(B(1212), 1), 22);
    CHECK(B::isPaliBhimInteger(B(1212)) == false);
    CHECK_EQ(B::sortBhimInteger(B(2121)), 1122);
    CHECK_EQ(B::absBhimInteger(B(-3)), 3);
    CHECK_EQ(B::maxBhimInteger(B(1), B(2)), 2);
    CHECK_EQ(B::minBhimInteger(B(1), B(2)), 1);
    CHECK_EQ(B::to_BhimInteger(std::string("-9")), -9);
    CHECK_EQ(to_Bhim(-321), -321);
    CHECK_EQ(to_Bhim(-9876543219876543LL), "-9876543219876543");
    CHECK_EQ(to_Bhim(std::string("-2112321321321312421534365777")), "-2112321321321312421534365777");
    CHECK_THROWS(to_Bhim(std::string("xyz")), std::invalid_argument);  // v1 accepted it
    CHECK_EQ(absBhim(B("-0")), 0);
    CHECK_EQ(absBhim(LLONG_MIN), "9223372036854775808");
}

static void testStreams() {
    SECTION("streams");
    {
        std::istringstream is("  -00123 456\n789abc +5 - x");
        B a, b, c, d;
        is >> a >> b >> c;
        CHECK_EQ(a, -123);
        CHECK_EQ(b, 456);
        CHECK_EQ(c, 789);
        CHECK(is.good());
        std::string rest;
        is >> rest;
        CHECK_EQ(rest, "abc");
        is >> d;
        CHECK_EQ(d, 5);
        B e(42);
        is >> e;  // "-" followed by space: no digits
        CHECK(is.fail());
        CHECK_EQ(e, 42);
    }
    {
        std::istringstream is("abc");
        B x(7);
        is >> x;
        CHECK(is.fail());
        CHECK_EQ(x, 7);  // v1 stored "abc"
    }
    {
        std::istringstream is("12345678901234567890123456789");
        B x;
        CHECK(static_cast<bool>(is >> x));
        CHECK_EQ(x, "12345678901234567890123456789");
        CHECK(is.eof());
    }
    {
        std::istringstream is("");
        B x(1);
        is >> x;
        CHECK(is.fail());
    }
    {
        std::ostringstream os;
        os << std::showpos << B(5) << " " << B(-5) << " " << B(0);
        CHECK_EQ(os.str(), "+5 -5 +0");
    }
    {
        std::ostringstream os;
        os.width(6);
        os.fill('.');
        os << B(-42);
        CHECK_EQ(os.str(), "...-42");
    }
}

static void testConversions() {
    SECTION("conversions");
    CHECK(B(LLONG_MAX).fits<long long>());
    CHECK(B(LLONG_MIN).fits<long long>());
    CHECK(!(B(LLONG_MAX) + 1).fits<long long>());
    CHECK(!(B(LLONG_MIN) - 1).fits<long long>());
    CHECK(B(ULLONG_MAX).fits<unsigned long long>());
    CHECK(!(B(ULLONG_MAX) + 1).fits<unsigned long long>());
    CHECK(!B(-1).fits<unsigned>());
    CHECK(B(0).fits<unsigned char>());
    CHECK(B(255).fits<unsigned char>());
    CHECK(!B(256).fits<unsigned char>());
    CHECK(B(-128).fits<signed char>());
    CHECK(!B(-129).fits<signed char>());
    CHECK(B(INT_MIN).fits<int>());
    CHECK(!B(static_cast<long long>(INT_MAX) + 1).fits<int>());
    CHECK(B(LLONG_MIN).to<long long>() == LLONG_MIN);
    CHECK(B(LLONG_MAX).to<long long>() == LLONG_MAX);
    CHECK(B(ULLONG_MAX).to<unsigned long long>() == ULLONG_MAX);
    CHECK(B(INT_MIN).to<int>() == INT_MIN);
    CHECK(B(-128).to<signed char>() == -128);
    CHECK(B(1000000000).to<int>() == 1000000000);
    CHECK(B("-1000000000000000000").toLongLong() == -1000000000000000000LL);
    CHECK_THROWS(B("9223372036854775808").toLongLong(), std::overflow_error);
    CHECK_THROWS(B(-1).to<unsigned>(), std::overflow_error);
    CHECK_THROWS(B(300).to<unsigned char>(), std::overflow_error);

    CHECK(!B(0));
    CHECK(static_cast<bool>(B(-3)));
    CHECK(B(0).sign() == 0 && B(-3).sign() == -1 && B(3).sign() == 1);
    CHECK(B(0).isZero() && B(0).isEven() && !B(0).isOdd());
    CHECK(B(-3).isOdd() && B(-4).isEven() && B(1000000001).isOdd());
    CHECK(B(5).isPositive() && !B(0).isPositive() && !B(-5).isPositive());

    // hash + containers
    std::unordered_set<B> set;
    set.insert(B("-0"));
    set.insert(B(0));
    set.insert(B("12345678901234567890"));
    set.insert(B("0012345678901234567890"));
    set.insert(B(-5));
    CHECK(set.size() == 3u);
    CHECK(std::hash<B>()(B("007")) == std::hash<B>()(B(7)));
    std::map<B, int> ordered;
    ordered[B(3)] = 1;
    ordered[B(-30)] = 2;
    ordered[B("300000000000000000000")] = 3;
    CHECK(ordered.begin()->second == 2);
    CHECK(ordered.rbegin()->second == 3);
    std::set<B> s;
    for (int i = 0; i < 20; ++i) s.insert(randomBig(30));
    B prev = s.empty() ? B() : *s.begin();
    for (std::set<B>::const_iterator it = s.begin(); it != s.end(); ++it) {
        CHECK(prev <= *it);
        prev = *it;
    }

    // swap / literals
    B a(1), b(2);
    swap(a, b);
    CHECK(a == 2 && b == 1);
    std::swap(a, b);
    CHECK(a == 1 && b == 2);
    CHECK_EQ(123456789012345678901234567890_bhim, "123456789012345678901234567890");
    CHECK_EQ(-5_bhim, -5);
}

static void testSampleCodeScenario() {
    // Everything the v1 README/SampleCode advertises, with its expected results.
    SECTION("v1 README scenario");
    B n1;
    B n2(123);
    B n3(static_cast<long long>(1234567898765432LL));
    B n4("7832467326423873423435");
    B n5(n3);
    CHECK_EQ(n1 + n2, 123);
    CHECK_EQ(n2 - n1, 123);
    CHECK_EQ(n1 * n2, 0);
    CHECK_EQ(n4 / n2, "63678596149787588808");
    CHECK_EQ(n2 + 5, 128);
    CHECK_EQ(n2 - 5, 118);
    CHECK_EQ(n2 * 5, 615);
    CHECK_EQ(n2 / 5, 24);
    CHECK_EQ(5 + n2, 128);
    CHECK_EQ(5 - n2, -118);
    CHECK_EQ(5 * n2, 615);
    CHECK_EQ(5 / n2, 0);
    CHECK(n3 == n5);
    CHECK(!(n3 != n5));
    n3 += n2;
    CHECK_EQ(n3, "1234567898765555");
    n3 -= n2;
    n3 *= n2;
    CHECK_EQ(n3, "151851851548148136");
    n3 /= n2;
    CHECK_EQ(n3, "1234567898765432");
    CHECK_EQ(factBhim(n2).digitCount(), 206u);
}

int main() {
    testConstruction();
    testParsing();
    testComparison();
    testAddSub();
    testIncDec();
    testMultiply();
    testDivision();
#ifdef __SIZEOF_INT128__
    testAgainstInt128();
#else
    std::cout << "(skipping __int128 fuzz: not supported by this compiler)\n";
#endif
    testPow();
    testPowModGcdSqrt();
    testFactorial();
    testDigitUtilities();
    testStreams();
    testConversions();
    testSampleCodeScenario();

    std::cout << "BhimInteger " << BHIM_INTEGER_VERSION << ": " << (g_checks - g_failures) << "/" << g_checks
              << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}
