#ifndef BHIM_INTEGER_H_INCLUDED
#define BHIM_INTEGER_H_INCLUDED

/******************************************************************************

    BhimInteger v2 - header-only arbitrary-precision signed integers (C++11+)

    Authors: Dhruv Kothari, Nishant Handge, Tanuj Mehta
    License: MIT (see LICENSE)

    Representation : sign + magnitude, little-endian limbs in base 10^9.
    Addition       : O(n)
    Multiplication : schoolbook below a threshold, Karatsuba above it
    Division       : Knuth's Algorithm D; Burnikel-Ziegler recursion for huge
                     operands; single-limb fast path
    Conversion     : O(n) to and from decimal strings

    Errors are reported with exceptions, never by terminating the program:
      std::invalid_argument  malformed numeric text, bad digit argument
      std::domain_error      division by zero, factorial/sqrt of a negative,
                             zero to a negative power, bad modulus
      std::overflow_error    result can't be represented (to<T>(), huge pow)

    Division truncates toward zero and % takes the sign of the dividend,
    exactly like the built-in integer types.

******************************************************************************/

#define BHIM_INTEGER_VERSION_MAJOR 2
#define BHIM_INTEGER_VERSION_MINOR 0
#define BHIM_INTEGER_VERSION_PATCH 0
#define BHIM_INTEGER_VERSION "2.0.0"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <istream>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace bhim {

/* ------------------------------------------------------------------------- */
/*  detail: unsigned magnitude arithmetic on little-endian base-10^9 limbs.   */
/*  Every function expects and returns "trimmed" vectors (no high zero limb)  */
/*  unless stated otherwise. Zero is the empty vector.                        */
/* ------------------------------------------------------------------------- */
namespace detail {

typedef std::uint32_t limb_t;
typedef std::uint64_t wide_t;
typedef std::vector<limb_t> limbs_t;

constexpr limb_t kBase = 1000000000u;
constexpr int kBaseDigits = 9;
constexpr std::size_t kKaratsubaThreshold = 40;

inline void trim(limbs_t& a) {
    while (!a.empty() && a.back() == 0) a.pop_back();
}

inline int cmpAbs(const limbs_t& a, const limbs_t& b) {
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    for (std::size_t i = a.size(); i-- > 0;)
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
}

// a += b * kBase^shift.  b must not point into a when shift > 0.
inline void addAbsShifted(limbs_t& a, const limb_t* b, std::size_t bn, std::size_t shift) {
    if (bn == 0) return;
    if (a.size() < bn + shift) a.resize(bn + shift, 0);
    limb_t carry = 0;
    for (std::size_t i = 0; i < bn; ++i) {
        limb_t s = a[i + shift] + b[i] + carry;  // < 2 * 10^9 + 1 < 2^32
        carry = s >= kBase ? 1u : 0u;
        a[i + shift] = carry ? s - kBase : s;
    }
    for (std::size_t k = bn + shift; carry; ++k) {
        if (k == a.size()) { a.push_back(1); break; }
        if (++a[k] == kBase) a[k] = 0; else carry = 0;
    }
}

inline void addAbs(limbs_t& a, const limbs_t& b) { addAbsShifted(a, b.data(), b.size(), 0); }

// a -= b * kBase^shift.  Requires a >= b * kBase^shift.
inline void subAbsShifted(limbs_t& a, const limb_t* b, std::size_t bn, std::size_t shift) {
    limb_t borrow = 0;
    for (std::size_t i = 0; i < bn; ++i) {
        limb_t sub = b[i] + borrow;  // <= 10^9
        limb_t& x = a[i + shift];
        if (x >= sub) { x -= sub; borrow = 0; }
        else { x = x + kBase - sub; borrow = 1; }
    }
    for (std::size_t k = bn + shift; borrow; ++k) {
        if (a[k] > 0) { --a[k]; borrow = 0; }
        else a[k] = kBase - 1;
    }
    trim(a);
}

inline void subAbs(limbs_t& a, const limbs_t& b) { subAbsShifted(a, b.data(), b.size(), 0); }

inline void incAbs(limbs_t& a) {
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (++a[i] < kBase) return;
        a[i] = 0;
    }
    a.push_back(1);
}

// Requires a != 0.
inline void decAbs(limbs_t& a) {
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i] > 0) { --a[i]; break; }
        a[i] = kBase - 1;
    }
    trim(a);
}

// a *= m, 0 <= m < kBase.
inline void mulSmall(limbs_t& a, limb_t m) {
    if (m == 0 || a.empty()) { a.clear(); return; }
    if (m == 1) return;
    wide_t carry = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        wide_t cur = static_cast<wide_t>(a[i]) * m + carry;
        a[i] = static_cast<limb_t>(cur % kBase);
        carry = cur / kBase;
    }
    if (carry) a.push_back(static_cast<limb_t>(carry));
}

// a /= d, returns a % d.  0 < d < kBase.
inline limb_t divSmall(limbs_t& a, limb_t d) {
    wide_t rem = 0;
    for (std::size_t i = a.size(); i-- > 0;) {
        wide_t cur = a[i] + rem * kBase;
        a[i] = static_cast<limb_t>(cur / d);
        rem = cur % d;
    }
    trim(a);
    return static_cast<limb_t>(rem);
}

// r[0 .. an+bn) += a * b, r must be zero-initialised by the caller.
inline void mulSchoolbook(const limb_t* a, std::size_t an, const limb_t* b, std::size_t bn, limb_t* r) {
    for (std::size_t i = 0; i < an; ++i) {
        const wide_t ai = a[i];
        if (ai == 0) continue;
        wide_t carry = 0;
        for (std::size_t j = 0; j < bn; ++j) {
            wide_t cur = r[i + j] + ai * b[j] + carry;  // < 2^64
            r[i + j] = static_cast<limb_t>(cur % kBase);
            carry = cur / kBase;
        }
        for (std::size_t k = i + bn; carry; ++k) {
            wide_t cur = r[k] + carry;
            r[k] = static_cast<limb_t>(cur % kBase);
            carry = cur / kBase;
        }
    }
}

// Product of two limb ranges (they may be untrimmed). Karatsuba for large inputs.
inline limbs_t mulRange(const limb_t* a, std::size_t an, const limb_t* b, std::size_t bn) {
    while (an && a[an - 1] == 0) --an;
    while (bn && b[bn - 1] == 0) --bn;
    if (!an || !bn) return limbs_t();
    if (an < bn) { std::swap(a, b); std::swap(an, bn); }

    limbs_t r;
    if (bn < kKaratsubaThreshold) {
        r.assign(an + bn, 0);
        mulSchoolbook(a, an, b, bn, r.data());
        trim(r);
        return r;
    }
    if (an >= 2 * bn) {
        // Unbalanced: multiply bn-sized slices of a by b.
        r.reserve(an + bn);
        for (std::size_t off = 0; off < an; off += bn) {
            const std::size_t len = (std::min)(bn, an - off);
            limbs_t p = mulRange(a + off, len, b, bn);
            addAbsShifted(r, p.data(), p.size(), off);
        }
        trim(r);
        return r;
    }
    // Balanced Karatsuba: x = x1 * B^h + x0.
    const std::size_t h = an / 2;  // h < bn because an < 2 * bn
    limbs_t z0 = mulRange(a, h, b, h);
    limbs_t z2 = mulRange(a + h, an - h, b + h, bn - h);
    limbs_t sa(a, a + h), sb(b, b + h);
    trim(sa); trim(sb);
    addAbsShifted(sa, a + h, an - h, 0);
    addAbsShifted(sb, b + h, bn - h, 0);
    trim(sa); trim(sb);
    limbs_t z1 = mulRange(sa.data(), sa.size(), sb.data(), sb.size());
    subAbs(z1, z0);
    subAbs(z1, z2);
    r.reserve(an + bn + 1);
    r = z0;
    addAbsShifted(r, z1.data(), z1.size(), h);
    addAbsShifted(r, z2.data(), z2.size(), 2 * h);
    trim(r);
    return r;
}

inline limbs_t mulAbs(const limbs_t& a, const limbs_t& b) {
    return mulRange(a.data(), a.size(), b.data(), b.size());
}

// q = a / b, r = a % b (magnitudes). b != 0. Outputs may alias inputs.
// Knuth, TAOCP vol. 2, 4.3.1, Algorithm D, in base 10^9. O(len(q) * len(b)).
inline void divModKnuth(const limbs_t& a, const limbs_t& b, limbs_t& qOut, limbs_t& rOut) {
    if (cmpAbs(a, b) < 0) {
        limbs_t r = a;
        qOut.clear();
        rOut.swap(r);
        return;
    }
    if (b.size() == 1) {
        limbs_t q = a;
        const limb_t rem = divSmall(q, b[0]);
        qOut.swap(q);
        rOut.clear();
        if (rem) rOut.push_back(rem);
        return;
    }
    // D1: normalise so that the divisor's top limb is >= kBase / 2.
    const limb_t norm = kBase / (b.back() + 1);
    limbs_t u = a, v = b;
    mulSmall(u, norm);
    mulSmall(v, norm);
    if (u.size() == a.size()) u.push_back(0);

    const std::size_t n = v.size();
    const std::size_t m = a.size() - n;
    limbs_t q(m + 1, 0);
    const wide_t vTop = v[n - 1], vSec = v[n - 2];

    for (std::size_t j = m + 1; j-- > 0;) {
        // D3: estimate the quotient limb from the top two limbs, then refine it.
        const wide_t num = static_cast<wide_t>(u[j + n]) * kBase + u[j + n - 1];
        wide_t qhat = num / vTop;
        wide_t rhat = num % vTop;
        if (qhat >= kBase) { qhat = kBase - 1; rhat = num - qhat * vTop; }
        while (rhat < kBase && qhat * vSec > rhat * kBase + u[j + n - 2]) {
            --qhat;
            rhat += vTop;
        }
        if (qhat == 0) continue;

        // D4: u[j .. j+n] -= qhat * v
        wide_t carry = 0;
        limb_t borrow = 0;
        for (std::size_t i = 0; i < n; ++i) {
            const wide_t p = qhat * v[i] + carry;
            carry = p / kBase;
            const limb_t sub = static_cast<limb_t>(p % kBase) + borrow;
            limb_t& x = u[i + j];
            if (x >= sub) { x -= sub; borrow = 0; }
            else { x = x + kBase - sub; borrow = 1; }
        }
        const wide_t top = carry + borrow;
        if (u[j + n] >= top) {
            u[j + n] = static_cast<limb_t>(u[j + n] - top);
        } else {
            // D6: qhat was one too large (rare); add v back.
            u[j + n] = static_cast<limb_t>(u[j + n] + kBase - top);
            --qhat;
            limb_t c = 0;
            for (std::size_t i = 0; i < n; ++i) {
                limb_t s = u[i + j] + v[i] + c;
                c = s >= kBase ? 1u : 0u;
                u[i + j] = c ? s - kBase : s;
            }
            u[j + n] = static_cast<limb_t>((u[j + n] + c) % kBase);
        }
        q[j] = static_cast<limb_t>(qhat);
    }
    trim(q);
    u.resize(n);
    trim(u);
    divSmall(u, norm);  // D8: un-normalise the remainder (exact)
    qOut.swap(q);
    rOut.swap(u);
}

/* Divide-and-conquer division (Burnikel & Ziegler, "Fast Recursive Division", 1998).
   Splits the work into half-size divisions whose cost is dominated by Karatsuba
   multiplications, so huge quotients cost O(M(n) log n) instead of O(n^2). */

constexpr std::size_t kDivThreshold = 60;  // limbs; below this Knuth D is faster

// x limbs [lo, hi), trimmed.
inline limbs_t sliceLimbs(const limbs_t& x, std::size_t lo, std::size_t hi) {
    if (hi > x.size()) hi = x.size();
    if (lo >= hi) return limbs_t();
    limbs_t r(x.begin() + static_cast<std::ptrdiff_t>(lo), x.begin() + static_cast<std::ptrdiff_t>(hi));
    trim(r);
    return r;
}

// x *= kBase^k
inline void shiftLimbsUp(limbs_t& x, std::size_t k) {
    if (!x.empty() && k) x.insert(x.begin(), k, 0);
}

inline void div2n1n(const limbs_t& a, const limbs_t& b, std::size_t n, limbs_t& q, limbs_t& r);

// Divides (a12 * B^n + a3) by b = b1 * B^n + b2, where b has 2n limbs and is normalised,
// a12 < B^n * b1 + ..., i.e. the quotient fits in n limbs.
inline void div3n2n(const limbs_t& a12, const limbs_t& a3, const limbs_t& b, const limbs_t& b1,
                    const limbs_t& b2, std::size_t n, limbs_t& q, limbs_t& r) {
    if (cmpAbs(sliceLimbs(a12, n, a12.size()), b1) == 0) {
        // Quotient estimate would overflow n limbs: use B^n - 1.
        q.assign(n, kBase - 1);
        r = a12;
        subAbsShifted(r, b1.data(), b1.size(), n);
        addAbs(r, b1);
    } else {
        div2n1n(a12, b1, n, q, r);
    }
    // r = r * B^n + a3 - q * b2, fixing up the (at most two) over-estimates of q.
    shiftLimbsUp(r, n);
    addAbs(r, a3);
    const limbs_t t = mulAbs(q, b2);
    if (cmpAbs(r, t) >= 0) {
        subAbs(r, t);
        return;
    }
    limbs_t deficit = t;
    subAbs(deficit, r);
    for (;;) {
        decAbs(q);
        if (cmpAbs(deficit, b) <= 0) {
            r = b;
            subAbs(r, deficit);
            return;
        }
        subAbs(deficit, b);
    }
}

// Requires a < B^n * b, b with exactly n limbs and a normalised top limb (>= kBase / 2).
inline void div2n1n(const limbs_t& a, const limbs_t& b, std::size_t n, limbs_t& q, limbs_t& r) {
    if (n < kDivThreshold || a.size() < n + kDivThreshold) {
        divModKnuth(a, b, q, r);
        return;
    }
    limbs_t ap = a, bp = b;
    const bool pad = (n & 1) != 0;
    if (pad) {  // make n even by scaling both by B (keeps b normalised)
        shiftLimbsUp(ap, 1);
        shiftLimbsUp(bp, 1);
        ++n;
    }
    const std::size_t half = n / 2;
    const limbs_t b1 = sliceLimbs(bp, half, n), b2 = sliceLimbs(bp, 0, half);
    limbs_t q1, q2, r1;
    div3n2n(sliceLimbs(ap, n, ap.size()), sliceLimbs(ap, half, n), bp, b1, b2, half, q1, r1);
    div3n2n(r1, sliceLimbs(ap, 0, half), bp, b1, b2, half, q2, r);
    if (pad && !r.empty()) r.erase(r.begin());  // undo the scaling (low limb is 0)
    // q = q1 * B^half + q2, with q2 < B^half
    q.swap(q2);
    if (!q1.empty()) {
        q.resize(half, 0);
        q.insert(q.end(), q1.begin(), q1.end());
    }
    trim(q);
}

// Schoolbook long division in base B^n, each "digit" step done by div2n1n.
inline void divModLarge(const limbs_t& a, const limbs_t& b, limbs_t& qOut, limbs_t& rOut) {
    const limb_t norm = kBase / (b.back() + 1);
    limbs_t u = a, v = b;
    mulSmall(u, norm);
    mulSmall(v, norm);
    const std::size_t n = v.size();
    const std::size_t chunks = (u.size() + n - 1) / n;
    limbs_t q(chunks * n, 0), rem;
    for (std::size_t i = chunks; i-- > 0;) {
        limbs_t cur = rem;
        shiftLimbsUp(cur, n);
        addAbs(cur, sliceLimbs(u, i * n, (i + 1) * n));
        limbs_t digit;
        div2n1n(cur, v, n, digit, rem);
        std::copy(digit.begin(), digit.end(), q.begin() + static_cast<std::ptrdiff_t>(i * n));
    }
    trim(q);
    divSmall(rem, norm);
    qOut.swap(q);
    rOut.swap(rem);
}

inline void divModAbs(const limbs_t& a, const limbs_t& b, limbs_t& qOut, limbs_t& rOut) {
    if (b.size() >= kDivThreshold && a.size() >= b.size() + kDivThreshold) divModLarge(a, b, qOut, rOut);
    else divModKnuth(a, b, qOut, rOut);
}

// Product lo * (lo+1) * ... * hi for 1 <= lo <= hi < kBase, by binary splitting.
inline limbs_t productRange(wide_t lo, wide_t hi) {
    if (hi - lo < 64) {
        limbs_t r(1, 1);
        wide_t acc = 1;
        for (wide_t x = lo; x <= hi; ++x) {
            if (acc * x >= kBase) { mulSmall(r, static_cast<limb_t>(acc)); acc = x; }
            else acc *= x;
        }
        mulSmall(r, static_cast<limb_t>(acc));
        return r;
    }
    const wide_t mid = lo + (hi - lo) / 2;
    return mulAbs(productRange(lo, mid), productRange(mid + 1, hi));
}

template <class T>
inline bool isNegativeValue(T v, std::true_type) { return v < 0; }
template <class T>
inline bool isNegativeValue(T, std::false_type) { return false; }

}  // namespace detail

class BhimInteger;

// Free functions (declared here so the class can befriend them).
BhimInteger absBhim(const BhimInteger& n);
BhimInteger powBhim(const BhimInteger& base, const BhimInteger& exponent);
BhimInteger powModBhim(const BhimInteger& base, const BhimInteger& exponent, const BhimInteger& modulus);
BhimInteger factBhim(const BhimInteger& n);
BhimInteger sqrtBhim(const BhimInteger& n);
std::pair<BhimInteger, BhimInteger> divModBhim(const BhimInteger& a, const BhimInteger& b);

class BhimInteger {
    typedef detail::limb_t limb_t;
    typedef detail::limbs_t limbs_t;

    bool neg_;      // never true for zero
    limbs_t mag_;   // little-endian base-10^9 limbs, trimmed; empty means 0

    template <class T>
    struct is_int_type
        : std::integral_constant<bool, std::is_integral<T>::value && !std::is_same<T, bool>::value> {};

public:
    /* --------------------------- construction --------------------------- */

    BhimInteger() noexcept : neg_(false) {}

    // Any built-in integer type, including long long min/max and unsigned long long.
    template <class T, typename std::enable_if<is_int_type<T>::value, int>::type = 0>
    BhimInteger(T value) : neg_(false) {
        typedef typename std::make_unsigned<T>::type U;
        U m;
        if (detail::isNegativeValue(value, std::is_signed<T>())) {
            neg_ = true;
            m = static_cast<U>(U(0) - static_cast<U>(value));
        } else {
            m = static_cast<U>(value);
        }
        while (m) {
            mag_.push_back(static_cast<limb_t>(m % detail::kBase));
            m = static_cast<U>(m / detail::kBase);
        }
    }

    // Decimal text: optional '+' or '-', then one or more digits. Leading zeros are allowed.
    // Throws std::invalid_argument on anything else (empty, "-", spaces, letters...).
    BhimInteger(const std::string& s) : neg_(false) { parseOrThrow(s.data(), s.size()); }
    BhimInteger(const char* s) : neg_(false) {
        if (!s) throw std::invalid_argument("BhimInteger: null string");
        parseOrThrow(s, std::strlen(s));
    }

    BhimInteger(const BhimInteger&) = default;
    BhimInteger(BhimInteger&&) noexcept = default;
    BhimInteger& operator=(const BhimInteger&) = default;
    BhimInteger& operator=(BhimInteger&&) noexcept = default;

    static bool isValid(const std::string& s) {
        bool n;
        limbs_t m;
        return parse(s.data(), s.size(), n, m);
    }
    // v1 name, kept for compatibility.
    static bool isInputCorrect(const std::string& s) { return isValid(s); }

    // Non-throwing parse: returns false (and leaves out untouched) on bad input.
    static bool tryParse(const std::string& s, BhimInteger& out) {
        bool n;
        limbs_t m;
        if (!parse(s.data(), s.size(), n, m)) return false;
        out.neg_ = n;
        out.mag_.swap(m);
        return true;
    }

    /* ---------------------------- inspection ---------------------------- */

    int sign() const noexcept { return mag_.empty() ? 0 : (neg_ ? -1 : 1); }
    bool isZero() const noexcept { return mag_.empty(); }
    bool isNegative() const noexcept { return neg_; }
    bool isPositive() const noexcept { return !neg_ && !mag_.empty(); }
    bool isEven() const noexcept { return mag_.empty() || (mag_[0] & 1u) == 0; }
    bool isOdd() const noexcept { return !isEven(); }
    explicit operator bool() const noexcept { return !mag_.empty(); }

    // Number of decimal digits of |*this| (1 for zero).
    std::size_t digitCount() const noexcept {
        if (mag_.empty()) return 1;
        std::size_t d = (mag_.size() - 1) * detail::kBaseDigits;
        for (limb_t top = mag_.back(); top; top /= 10) ++d;
        return d;
    }

    std::string toString() const {
        if (mag_.empty()) return "0";
        // Write digits right-to-left straight into a pre-sized buffer.
        std::string s(digitCount() + (neg_ ? 1 : 0), '0');
        std::size_t pos = s.size();
        for (std::size_t i = 0; i + 1 < mag_.size(); ++i) {
            limb_t v = mag_[i];
            for (int k = 0; k < detail::kBaseDigits; ++k) {
                s[--pos] = static_cast<char>('0' + v % 10);
                v /= 10;
            }
        }
        for (limb_t top = mag_.back(); top; top /= 10) s[--pos] = static_cast<char>('0' + top % 10);
        if (neg_) s[0] = '-';
        return s;
    }

    // True if the value is representable as integer type T.
    template <class T>
    bool fits() const noexcept {
        static_assert(is_int_type<T>::value, "BhimInteger::fits<T>() needs an integer type");
        typename std::make_unsigned<T>::type m;
        return magnitudeIfFits<T>(m);
    }

    // Checked conversion; throws std::overflow_error if the value doesn't fit in T.
    template <class T>
    T to() const {
        static_assert(is_int_type<T>::value, "BhimInteger::to<T>() needs an integer type");
        typedef typename std::make_unsigned<T>::type U;
        U m;
        if (!magnitudeIfFits<T>(m)) throw std::overflow_error("BhimInteger: value does not fit in the target type");
        if (!neg_) return static_cast<T>(m);
        // -(m) computed without overflowing for the minimum value.
        return static_cast<T>(-static_cast<T>(m - 1) - 1);
    }

    long long toLongLong() const { return to<long long>(); }

    std::size_t hash() const noexcept {
        std::size_t h = neg_ ? static_cast<std::size_t>(0x9e3779b9u) : 0u;
        for (std::size_t i = 0; i < mag_.size(); ++i)
            h ^= static_cast<std::size_t>(mag_[i]) + 0x9e3779b9u + (h << 6) + (h >> 2);
        return h;
    }

    /* ------------------------------ mutation ----------------------------- */

    BhimInteger& negate() noexcept {
        if (!mag_.empty()) neg_ = !neg_;
        return *this;
    }

    void swap(BhimInteger& o) noexcept {
        std::swap(neg_, o.neg_);
        mag_.swap(o.mag_);
    }
    friend void swap(BhimInteger& a, BhimInteger& b) noexcept { a.swap(b); }

    /* ------------------------------ arithmetic --------------------------- */

    BhimInteger& operator+=(const BhimInteger& o) { addSigned(o, o.neg_); return *this; }
    BhimInteger& operator-=(const BhimInteger& o) {
        if (this == &o) { clear(); return *this; }
        addSigned(o, !o.neg_ && !o.mag_.empty());
        return *this;
    }
    BhimInteger& operator*=(const BhimInteger& o) {
        const bool n = neg_ != o.neg_;
        mag_ = detail::mulAbs(mag_, o.mag_);
        neg_ = n && !mag_.empty();
        return *this;
    }
    BhimInteger& operator/=(const BhimInteger& o) {
        if (o.mag_.empty()) throw std::domain_error("BhimInteger: division by zero");
        const bool n = neg_ != o.neg_;
        limbs_t r;
        detail::divModAbs(mag_, o.mag_, mag_, r);
        neg_ = n && !mag_.empty();
        return *this;
    }
    BhimInteger& operator%=(const BhimInteger& o) {
        if (o.mag_.empty()) throw std::domain_error("BhimInteger: division by zero");
        limbs_t q;
        detail::divModAbs(mag_, o.mag_, q, mag_);
        neg_ = neg_ && !mag_.empty();
        return *this;
    }

    BhimInteger& operator++() {
        if (!neg_) detail::incAbs(mag_);
        else { detail::decAbs(mag_); neg_ = !mag_.empty(); }
        return *this;
    }
    BhimInteger& operator--() {
        if (neg_ || mag_.empty()) { detail::incAbs(mag_); neg_ = true; }
        else detail::decAbs(mag_);
        return *this;
    }
    BhimInteger operator++(int) { BhimInteger old(*this); ++*this; return old; }
    BhimInteger operator--(int) { BhimInteger old(*this); --*this; return old; }

    // Hidden friends: work with any mix of BhimInteger, built-in integers and strings,
    // with temporaries and with const objects.
    friend BhimInteger operator+(const BhimInteger& a) { return a; }
    friend BhimInteger operator-(BhimInteger a) { a.negate(); return a; }
    friend BhimInteger operator+(BhimInteger a, const BhimInteger& b) { a += b; return a; }
    friend BhimInteger operator-(BhimInteger a, const BhimInteger& b) { a -= b; return a; }
    friend BhimInteger operator*(const BhimInteger& a, const BhimInteger& b) {
        BhimInteger r;
        r.mag_ = detail::mulAbs(a.mag_, b.mag_);
        r.neg_ = (a.neg_ != b.neg_) && !r.mag_.empty();
        return r;
    }
    friend BhimInteger operator/(BhimInteger a, const BhimInteger& b) { a /= b; return a; }
    friend BhimInteger operator%(BhimInteger a, const BhimInteger& b) { a %= b; return a; }

    /* ------------------------------ comparison --------------------------- */

    // Returns -1, 0 or 1.
    static int compare(const BhimInteger& a, const BhimInteger& b) noexcept {
        if (a.neg_ != b.neg_) return a.neg_ ? -1 : 1;
        const int c = detail::cmpAbs(a.mag_, b.mag_);
        return a.neg_ ? -c : c;
    }
    friend bool operator==(const BhimInteger& a, const BhimInteger& b) noexcept {
        return a.neg_ == b.neg_ && a.mag_ == b.mag_;
    }
    friend bool operator!=(const BhimInteger& a, const BhimInteger& b) noexcept { return !(a == b); }
    friend bool operator<(const BhimInteger& a, const BhimInteger& b) noexcept { return compare(a, b) < 0; }
    friend bool operator>(const BhimInteger& a, const BhimInteger& b) noexcept { return compare(a, b) > 0; }
    friend bool operator<=(const BhimInteger& a, const BhimInteger& b) noexcept { return compare(a, b) <= 0; }
    friend bool operator>=(const BhimInteger& a, const BhimInteger& b) noexcept { return compare(a, b) >= 0; }

    /* -------------------------------- streams ---------------------------- */

    // Honours std::showpos and the stream width/fill.
    friend std::ostream& operator<<(std::ostream& os, const BhimInteger& x) {
        if (!x.neg_ && (os.flags() & std::ios_base::showpos)) return os << ('+' + x.toString());
        return os << x.toString();
    }

    // Reads like a built-in integer: skips leading whitespace, takes an optional sign and
    // the longest run of digits. Sets failbit (value unchanged) if no digit was found.
    friend std::istream& operator>>(std::istream& is, BhimInteger& x) {
        std::istream::sentry guard(is);
        if (!guard) return is;
        typedef std::istream::traits_type traits;
        std::string buf;
        traits::int_type c = is.peek();
        if (c == traits::to_int_type('+') || c == traits::to_int_type('-')) {
            buf.push_back(traits::to_char_type(c));
            is.get();
            c = is.peek();
        }
        while (!traits::eq_int_type(c, traits::eof())) {
            const char ch = traits::to_char_type(c);
            if (ch < '0' || ch > '9') break;
            buf.push_back(ch);
            is.get();
            c = is.peek();
        }
        bool n;
        limbs_t m;
        if (parse(buf.data(), buf.size(), n, m)) {
            x.neg_ = n;
            x.mag_.swap(m);
        } else {
            is.setstate(std::ios_base::failbit);
        }
        return is;
    }

    /* ------------------- v1 compatibility (prefer the free functions) ------------------- */

    static BhimInteger to_BhimInteger(const BhimInteger& n) { return n; }
    static BhimInteger absBhimInteger(const BhimInteger& n) { return absBhim(n); }
    static BhimInteger factBhimInteger(const BhimInteger& n) { return factBhim(n); }
    static BhimInteger powBhimInteger(const BhimInteger& b, const BhimInteger& e) { return powBhim(b, e); }
    static BhimInteger maxBhimInteger(const BhimInteger& a, const BhimInteger& b) { return a < b ? b : a; }
    static BhimInteger minBhimInteger(const BhimInteger& a, const BhimInteger& b) { return b < a ? b : a; }
    static BhimInteger revBhimInteger(const BhimInteger& n);
    static std::size_t countBhimInteger(const BhimInteger& n, int digit);
    static BhimInteger eraseBhimInteger(const BhimInteger& n, int digit);
    static bool isPaliBhimInteger(const BhimInteger& n);
    static BhimInteger sortBhimInteger(const BhimInteger& n);

private:
    friend BhimInteger powBhim(const BhimInteger&, const BhimInteger&);
    friend BhimInteger powModBhim(const BhimInteger&, const BhimInteger&, const BhimInteger&);
    friend BhimInteger factBhim(const BhimInteger&);
    friend BhimInteger sqrtBhim(const BhimInteger&);
    friend std::pair<BhimInteger, BhimInteger> divModBhim(const BhimInteger&, const BhimInteger&);

    void clear() noexcept { neg_ = false; mag_.clear(); }

    // *this += (negB ? -|b| : |b|)
    void addSigned(const BhimInteger& b, bool negB) {
        if (b.mag_.empty()) return;
        if (&b == this) {  // x += x
            const BhimInteger copy(b);
            addSigned(copy, negB);
            return;
        }
        if (neg_ == negB) {
            detail::addAbs(mag_, b.mag_);
            neg_ = negB;
            return;
        }
        const int c = detail::cmpAbs(mag_, b.mag_);
        if (c == 0) { clear(); return; }
        if (c > 0) {
            detail::subAbs(mag_, b.mag_);
        } else {
            limbs_t t = b.mag_;
            detail::subAbs(t, mag_);
            mag_.swap(t);
            neg_ = negB;
        }
    }

    template <class T>
    bool magnitudeIfFits(typename std::make_unsigned<T>::type& out) const noexcept {
        typedef typename std::make_unsigned<T>::type U;
        typedef typename std::conditional<(sizeof(U) > sizeof(unsigned long long)), U, unsigned long long>::type W;
        if (neg_ && !std::is_signed<T>::value) return false;
        const W limit = neg_ ? static_cast<W>(static_cast<U>(U(0) - static_cast<U>((std::numeric_limits<T>::min)())))
                             : static_cast<W>((std::numeric_limits<T>::max)());
        W acc = 0;
        for (std::size_t i = mag_.size(); i-- > 0;) {
            if (mag_[i] > limit) return false;
            if (acc > (limit - mag_[i]) / detail::kBase) return false;
            acc = acc * detail::kBase + mag_[i];
        }
        out = static_cast<U>(acc);
        return true;
    }

    static bool parse(const char* p, std::size_t n, bool& negOut, limbs_t& out) {
        std::size_t i = 0;
        bool negative = false;
        if (i < n && (p[i] == '+' || p[i] == '-')) { negative = p[i] == '-'; ++i; }
        if (i == n) return false;
        for (std::size_t j = i; j < n; ++j)
            if (p[j] < '0' || p[j] > '9') return false;
        while (i < n && p[i] == '0') ++i;
        limbs_t m;
        m.reserve((n - i) / detail::kBaseDigits + 1);
        for (std::size_t end = n; end > i;) {
            const std::size_t start = end - i >= static_cast<std::size_t>(detail::kBaseDigits) ? end - detail::kBaseDigits : i;
            limb_t v = 0;
            for (std::size_t k = start; k < end; ++k) v = v * 10 + static_cast<limb_t>(p[k] - '0');
            m.push_back(v);
            end = start;
        }
        negOut = negative && !m.empty();
        out.swap(m);
        return true;
    }

    void parseOrThrow(const char* p, std::size_t n) {
        if (!parse(p, n, neg_, mag_)) {
            std::string shown(p, (std::min)(n, static_cast<std::size_t>(40)));
            if (n > 40) shown += "...";
            throw std::invalid_argument("BhimInteger: invalid integer \"" + shown + "\"");
        }
    }
};

/* ------------------------------------------------------------------------- */
/*  Free functions                                                            */
/* ------------------------------------------------------------------------- */

inline std::string to_string(const BhimInteger& n) { return n.toString(); }

// Explicit conversion helper kept from v1: to_Bhim(42), to_Bhim("123"), to_Bhim(str).
inline BhimInteger to_Bhim(const BhimInteger& n) { return n; }

inline BhimInteger absBhim(const BhimInteger& n) { return n.isNegative() ? -n : n; }
inline BhimInteger abs(const BhimInteger& n) { return absBhim(n); }

inline BhimInteger maxBhim(const BhimInteger& a, const BhimInteger& b) { return a < b ? b : a; }
inline BhimInteger minBhim(const BhimInteger& a, const BhimInteger& b) { return b < a ? b : a; }

// {quotient, remainder} with C++ semantics (truncation toward zero), in one division.
inline std::pair<BhimInteger, BhimInteger> divModBhim(const BhimInteger& a, const BhimInteger& b) {
    if (b.isZero()) throw std::domain_error("BhimInteger: division by zero");
    std::pair<BhimInteger, BhimInteger> res;
    detail::divModAbs(a.mag_, b.mag_, res.first.mag_, res.second.mag_);
    res.first.neg_ = (a.neg_ != b.neg_) && !res.first.mag_.empty();
    res.second.neg_ = a.neg_ && !res.second.mag_.empty();
    return res;
}

// Integer power. Exponent 0 gives 1 (including 0^0). For negative exponents the result is
// the truncated value: 1^-n = 1, (-1)^-n = +-1, otherwise 0; 0^-n throws std::domain_error.
inline BhimInteger powBhim(const BhimInteger& base, const BhimInteger& exponent) {
    const bool unitBase = base.mag_.size() == 1 && base.mag_[0] == 1;
    if (exponent.isNegative()) {
        if (base.isZero()) throw std::domain_error("powBhim: zero cannot be raised to a negative power");
        if (!unitBase) return BhimInteger();
        return (base.isNegative() && exponent.isOdd()) ? BhimInteger(-1) : BhimInteger(1);
    }
    if (exponent.isZero()) return BhimInteger(1);
    if (base.isZero()) return BhimInteger();
    if (unitBase) return (base.isNegative() && exponent.isOdd()) ? BhimInteger(-1) : BhimInteger(1);
    if (!exponent.fits<unsigned long long>())
        throw std::overflow_error("powBhim: exponent too large");
    const unsigned long long e = exponent.to<unsigned long long>();
    // The result has at least e * (base limbs - 1) + 1 limbs; refuse absurd sizes up front.
    if (e > static_cast<unsigned long long>((std::numeric_limits<std::ptrdiff_t>::max)() / 16) / base.mag_.size())
        throw std::overflow_error("powBhim: result too large");

    // Left-to-right binary exponentiation: square, then multiply by the (small) base.
    int bit = 63;
    while (!((e >> bit) & 1ull)) --bit;
    BhimInteger r;
    r.mag_ = base.mag_;
    const bool smallBase = base.mag_.size() == 1;
    for (--bit; bit >= 0; --bit) {
        r.mag_ = detail::mulAbs(r.mag_, r.mag_);
        if ((e >> bit) & 1ull) {
            if (smallBase) detail::mulSmall(r.mag_, base.mag_[0]);
            else r.mag_ = detail::mulAbs(r.mag_, base.mag_);
        }
    }
    r.neg_ = base.isNegative() && (e & 1ull);
    return r;
}

// (base ^ exponent) mod |modulus|, result in [0, |modulus|). exponent must be >= 0.
inline BhimInteger powModBhim(const BhimInteger& base, const BhimInteger& exponent, const BhimInteger& modulus) {
    if (modulus.isZero()) throw std::domain_error("powModBhim: modulus is zero");
    if (exponent.isNegative()) throw std::domain_error("powModBhim: negative exponent");
    const detail::limbs_t& m = modulus.mag_;
    detail::limbs_t q, b, r(1, 1), e = exponent.mag_;
    detail::divModAbs(base.mag_, m, q, b);
    if (base.isNegative() && !b.empty()) {  // bring a negative base into [0, m)
        detail::limbs_t t = m;
        detail::subAbs(t, b);
        b.swap(t);
    }
    if (m.size() == 1 && m[0] == 1) r.clear();
    // Right-to-left binary exponentiation, reducing after every product.
    while (!e.empty()) {
        if (e[0] & 1u) detail::divModAbs(detail::mulAbs(r, b), m, q, r);
        detail::divSmall(e, 2);
        if (e.empty()) break;
        detail::divModAbs(detail::mulAbs(b, b), m, q, b);
    }
    BhimInteger res;
    res.mag_.swap(r);
    return res;
}

inline BhimInteger gcdBhim(BhimInteger a, BhimInteger b) {
    if (a.isNegative()) a.negate();
    if (b.isNegative()) b.negate();
    while (!b.isZero()) {
        a %= b;
        a.swap(b);
    }
    return a;
}

inline BhimInteger lcmBhim(const BhimInteger& a, const BhimInteger& b) {
    if (a.isZero() || b.isZero()) return BhimInteger();
    return absBhim(a / gcdBhim(a, b) * b);
}

// floor(sqrt(n)) for n >= 0 (Newton's method from an over-estimate).
inline BhimInteger sqrtBhim(const BhimInteger& n) {
    if (n.isNegative()) throw std::domain_error("sqrtBhim: negative argument");
    if (n < 2) return n;
    // x0 = 10^ceil(d/2) > sqrt(n)
    const std::size_t half = (n.digitCount() + 1) / 2;
    BhimInteger x;
    x.mag_.assign(half / detail::kBaseDigits + 1, 0);
    detail::limb_t p = 1;
    for (std::size_t i = 0; i < half % detail::kBaseDigits; ++i) p *= 10;
    x.mag_.back() = p;
    for (;;) {
        BhimInteger y = x + n / x;
        detail::divSmall(y.mag_, 2);
        if (!(y < x)) return x;
        x.swap(y);
    }
}

// n! for 0 <= n < 10^9 (binary-splitting product + Karatsuba).
inline BhimInteger factBhim(const BhimInteger& n) {
    if (n.isNegative()) throw std::domain_error("factBhim: negative argument");
    if (!n.fits<unsigned long long>() || n.to<unsigned long long>() >= detail::kBase)
        throw std::overflow_error("factBhim: argument too large");
    const unsigned long long k = n.to<unsigned long long>();
    BhimInteger r(1);
    if (k >= 2) r.mag_ = detail::productRange(2, k);
    return r;
}

/* ------------------------------- digit utilities ------------------------------- */
// These work on the decimal digits of |n| and keep the sign of n.

namespace detail {
inline int checkedDigit(int digit) {
    if (digit < 0 || digit > 9) throw std::invalid_argument("BhimInteger: digit must be in the range 0..9");
    return digit;
}
inline BhimInteger withSignOf(const BhimInteger& n, const std::string& digits) {
    BhimInteger r(digits.empty() ? std::string("0") : digits);
    if (n.isNegative()) r.negate();
    return r;
}
}  // namespace detail

// Digits reversed: revBhim(120) == 21, revBhim(-123) == -321.
inline BhimInteger revBhim(const BhimInteger& n) {
    std::string s = absBhim(n).toString();
    std::reverse(s.begin(), s.end());
    return detail::withSignOf(n, s);
}

// How many times `digit` appears in |n|. countBhim(0, 0) == 1.
inline std::size_t countBhim(const BhimInteger& n, int digit) {
    const char c = static_cast<char>('0' + detail::checkedDigit(digit));
    const std::string s = absBhim(n).toString();
    return static_cast<std::size_t>(std::count(s.begin(), s.end(), c));
}

// |n| with every `digit` removed; 0 if nothing is left.
inline BhimInteger eraseBhim(const BhimInteger& n, int digit) {
    const char c = static_cast<char>('0' + detail::checkedDigit(digit));
    std::string s = absBhim(n).toString();
    s.erase(std::remove(s.begin(), s.end(), c), s.end());
    return detail::withSignOf(n, s);
}

// True if the digits of |n| read the same both ways.
inline bool isPaliBhim(const BhimInteger& n) {
    const std::string s = absBhim(n).toString();
    return std::equal(s.begin(), s.begin() + static_cast<std::ptrdiff_t>(s.size() / 2), s.rbegin());
}

// Digits sorted ascending (zeros become leading zeros and vanish) or descending.
inline BhimInteger sortBhim(const BhimInteger& n, bool descending = false) {
    std::string s = absBhim(n).toString();
    if (descending) std::sort(s.begin(), s.end(), std::greater<char>());
    else std::sort(s.begin(), s.end());
    return detail::withSignOf(n, s);
}

// Sum of the decimal digits of |n|.
inline unsigned long long digitSumBhim(const BhimInteger& n) {
    const std::string s = n.toString();
    unsigned long long sum = 0;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (s[i] != '-') sum += static_cast<unsigned long long>(s[i] - '0');
    return sum;
}

inline BhimInteger BhimInteger::revBhimInteger(const BhimInteger& n) { return revBhim(n); }
inline std::size_t BhimInteger::countBhimInteger(const BhimInteger& n, int d) { return countBhim(n, d); }
inline BhimInteger BhimInteger::eraseBhimInteger(const BhimInteger& n, int d) { return eraseBhim(n, d); }
inline bool BhimInteger::isPaliBhimInteger(const BhimInteger& n) { return isPaliBhim(n); }
inline BhimInteger BhimInteger::sortBhimInteger(const BhimInteger& n) { return sortBhim(n); }

namespace literals {
// 123456789012345678901234567890_bhim
inline BhimInteger operator""_bhim(const char* digits) { return BhimInteger(digits); }
}  // namespace literals

}  // namespace bhim

namespace std {
template <>
struct hash<bhim::BhimInteger> {
    std::size_t operator()(const bhim::BhimInteger& n) const noexcept { return n.hash(); }
};
}  // namespace std

// v1 put everything in the global namespace; keep that working unless opted out.
#ifndef BHIM_NO_GLOBAL_NAMES
using bhim::BhimInteger;
using bhim::absBhim;
using bhim::countBhim;
using bhim::digitSumBhim;
using bhim::divModBhim;
using bhim::eraseBhim;
using bhim::factBhim;
using bhim::gcdBhim;
using bhim::isPaliBhim;
using bhim::lcmBhim;
using bhim::maxBhim;
using bhim::minBhim;
using bhim::powBhim;
using bhim::powModBhim;
using bhim::revBhim;
using bhim::sortBhim;
using bhim::sqrtBhim;
using bhim::to_Bhim;
using namespace bhim::literals;
#endif

#endif  // BHIM_INTEGER_H_INCLUDED
