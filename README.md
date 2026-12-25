![BhimIntegers: arbitrary-precision integers for C++, in one header](assets/banner.svg)

# BhimIntegers

[![CI](https://github.com/kothariji/BhimIntegers/actions/workflows/ci.yml/badge.svg)](https://github.com/kothariji/BhimIntegers/actions/workflows/ci.yml)
[![Docs](https://img.shields.io/badge/docs-kothariji.github.io%2FBhimIntegers-1f3fa6)](https://kothariji.github.io/BhimIntegers/)
[![C++11](https://img.shields.io/badge/C%2B%2B-11%20to%2023-1b2230)](#installation)
[![License: MIT](https://img.shields.io/badge/license-MIT-1b2230)](LICENSE)

**[Read the docs](https://kothariji.github.io/BhimIntegers/)**, with a live worked example, the full reference and benchmarks.

`BhimInteger` is a signed integer type with no size limit. Use it when values outgrow
`long long`: factorials, huge powers, modular arithmetic, competitive programming, or
exact arithmetic in general. Drop in one header and it works with GCC, Clang and MSVC
from C++11 up.

**v2** is a rewrite. The v1 API still works, but every operation now gives the right
answer for negative numbers, leading zeros and huge operands. Errors throw instead of
killing your program, and large operations are 50–800× faster. See
[what changed](#whats-new-in-v2) and [migrating from v1](#migrating-from-v1).

```c++
#include <iostream>
#include "BhimInteger.h"

int main() {
    BhimInteger a("-123456789012345678901234567890");
    BhimInteger b = 987654321;

    std::cout << a * b << "\n";              // -121932631124828532112482853211126352690
    std::cout << a / b << " " << a % b << "\n";  // -124999998873437499901 -574845669
    std::cout << powBhim(2, 200) << "\n";    // 1606938044258990275541962092341162602522202993782792835301376
    std::cout << factBhim(1000).digitCount() << "\n";  // 2568
    std::cout << (a < b) << "\n";            // 1
}
```

## Installation

Copy [`BhimInteger.h`](BhimInteger.h) into your project and include it:

```c++
#include "BhimInteger.h"   // the actual path may vary
```

There's nothing to build and nothing to link. You need C++11 or newer.

## Declaring a variable

```c++
BhimInteger n1;                                  // 0
BhimInteger n2(123);                             // any built-in integer type
BhimInteger n3(1234567898765432LL);              // long long, unsigned long long, short, ...
BhimInteger n4("7832467326423873423435");        // decimal string (const char* or std::string)
BhimInteger n5(n3);                              // copy
BhimInteger n6 = -42;                            // implicit from integers
BhimInteger n7 = 123456789012345678901234567890_bhim;  // literal suffix
```

Strings may have one leading `+` or `-` and leading zeros (`"-007"` is `-7`). Anything
else (`""`, `"-"`, `" 1"`, `"12a"`, `"1e5"`) throws `std::invalid_argument`. To check
first without catching, use `BhimInteger::isValid(s)` or `BhimInteger::tryParse(s, out)`.

## Converting to and from BhimInteger

```c++
BhimInteger x = to_Bhim(-321);                   // to_Bhim works on ints, long longs and strings
BhimInteger y = to_Bhim(std::string("-2112321321321312421534365777"));

std::string s = x.toString();                    // or to_string(x)
long long v   = x.toLongLong();                  // throws std::overflow_error if it doesn't fit
int i         = x.to<int>();                     // any integer type, checked
bool ok       = y.fits<long long>();             // false
```

## Arithmetic

Every operator works with any mix of `BhimInteger`, built-in integers and numeric strings,
on temporaries and on `const` objects:

```c++
n1 + n2;   n2 - n1;   n1 * n2;   n4 / n2;   n4 % n2;   -n4;
n2 + 5;    5 - n2;    n2 * 10000000000LL;   (n1 + n2) * (n3 - 7);
n3 += n2;  n3 -= n2;  n3 *= n2;  n3 /= n2;  n3 %= n2;
++n2;  --n2;  n2++;  n2--;
```

`/` truncates toward zero and `%` takes the sign of the dividend, just like `int`:
`-7 / 2 == -3` and `-7 % 2 == -1`. Dividing by zero throws `std::domain_error`.
Use `divModBhim(a, b)` to get `{quotient, remainder}` from a single division.

## Comparison

`==  !=  <  <=  >  >=` work on any mix of types, as does `BhimInteger::compare(a, b)`,
which returns -1, 0 or 1. Values are always normalized, so `BhimInteger("-0") == 0` and
`BhimInteger("007") == 7`. `BhimInteger` also works as a key in `std::map`, `std::set`
and `std::unordered_set` (there is a `std::hash` specialization).

## Streams

```c++
std::cin >> n;                          // reads like an int: optional sign, then digits
if (!(std::cin >> n)) { /* not a number: failbit is set, n is unchanged */ }
std::cout << n << std::showpos << n;    // honours showpos, width and fill
```

## Functions

| Function | Result |
|---|---|
| `absBhim(n)` / `abs(n)` | absolute value |
| `maxBhim(a, b)`, `minBhim(a, b)` | larger / smaller value |
| `powBhim(base, exp)` | `base^exp` by binary exponentiation; `0^0 = 1`; for negative exponents the truncated result (`1`, `±1` or `0`); `0^-n` throws |
| `powModBhim(base, exp, mod)` | `base^exp` reduced modulo `abs(mod)`, in `[0, abs(mod))` |
| `factBhim(n)` | `n!` for `0 <= n < 10^9`; negative `n` throws |
| `gcdBhim(a, b)`, `lcmBhim(a, b)` | greatest common divisor / least common multiple (non-negative) |
| `sqrtBhim(n)` | `floor(sqrt(n))`; negative `n` throws |
| `divModBhim(a, b)` | `std::pair{a / b, a % b}` |
| `n.sign()`, `n.isZero()`, `n.isNegative()`, `n.isPositive()`, `n.isEven()`, `n.isOdd()` | quick tests |
| `n.digitCount()` | number of decimal digits |
| `n.negate()`, `swap(a, b)` | in place |

### Digit utilities

These work on the decimal digits of `|n|` and keep the sign of `n`:

| Function | Example |
|---|---|
| `revBhim(n)` | `revBhim(-120) == -21` |
| `countBhim(n, d)` | `countBhim(1666626, 6) == 5` |
| `eraseBhim(n, d)` | `eraseBhim(1454474, 4) == 157` |
| `isPaliBhim(n)` | `isPaliBhim(-12321) == true` |
| `sortBhim(n)`, `sortBhim(n, true)` | `sortBhim(3021) == 123`, `sortBhim(3021, true) == 3210` |
| `digitSumBhim(n)` | `digitSumBhim(-999) == 27` |

A digit argument outside `0..9` throws `std::invalid_argument`.

## Errors

v2 never prints to `stderr` and never terminates your program. It throws:

| Exception | When |
|---|---|
| `std::invalid_argument` | malformed numeric string, digit outside `0..9` |
| `std::domain_error` | division or modulo by zero, `factBhim`/`sqrtBhim` of a negative, `powBhim(0, negative)`, `powModBhim` with modulus 0 or a negative exponent |
| `std::overflow_error` | `to<T>()`/`toLongLong()` out of range, an exponent or factorial argument too large to compute |

## Namespaces

Everything lives in `namespace bhim`. For v1 compatibility the header also adds
`BhimInteger`, the `...Bhim` functions and the `_bhim` literal to the global namespace.
To keep the global namespace clean, `#define BHIM_NO_GLOBAL_NAMES` before including the
header and use `bhim::BhimInteger`.

## Performance

v2 stores numbers in base 10⁹ (nine decimal digits per 32-bit limb), not as strings.

| | v2 algorithm | complexity |
|---|---|---|
| `+ -` | limb-wise with carry | O(n) |
| `*` | schoolbook below 40 limbs, Karatsuba above | O(n^1.58) |
| `/ %` | single-limb fast path, Knuth's Algorithm D, Burnikel–Ziegler recursion for huge operands | O(n·m), then O(M(n) log n) |
| `powBhim` | binary exponentiation | O(M(result) · log e) |
| `factBhim` | binary-splitting product | much faster than repeated multiplication |
| parse / print | 9 digits per limb | O(n) |

Measured with `bench/bench.cpp` (`make bench`), using the same source for both versions
and `g++ -O2` on an Apple M4:

| operation | v1 | v2 | speedup |
|---|---:|---:|---:|
| add, 100k + 100k digits | 0.362 ms | 0.185 ms | 2× |
| multiply, 1k × 1k digits | 1.653 ms | 0.013 ms | 127× |
| multiply, 10k × 10k digits | 168.6 ms | 0.410 ms | 411× |
| divide, 20k digits / int | 0.073 ms | 0.033 ms | 2× |
| divide, 20k / 10k digits | wrong answer | 0.853 ms | — |
| factorial(3000) | 18.0 ms | 0.323 ms | 56× |
| pow(7, 5000) | 40.8 ms | 0.054 ms | 756× |

v2 also handles sizes far beyond v1's reach: `factBhim(100000)` takes about 0.25 s,
`powBhim(3, 1000000)` about 0.1 s, a 1M × 1M digit product about 0.8 s and a
2M / 1M digit division about 1.6 s.

## Testing

```sh
make test       # unit + property + fuzz tests, then Python reference vectors
make sanitize   # the same under AddressSanitizer + UndefinedBehaviorSanitizer
make sample     # build and run SampleCode.cpp
make bench      # micro-benchmarks
make test CXX=g++ STD=c++20     # pick the compiler / standard
```

* `tests/test_main.cpp` has about 1.66 million checks. It covers every edge case listed
  under [bugs fixed](#bugs-fixed-from-v1) and the limb boundaries (999999999 + 1, borrows
  across zero limbs). It has algebraic property tests on random 400-digit numbers, a
  200,000-case differential fuzz against `__int128`, Karatsuba checked against
  schoolbook, adversarial divisors that force Knuth D's rare correction steps, and the
  divide-and-conquer division checked against Knuth D.
* `tests/gen_vectors.py` uses Python's exact integers to produce 25,000+ reference
  results, with operands up to 20,000 digits, and `tests/test_vectors.cpp` checks every
  one.
* `tests/test_compile.cpp` checks that the header is self-contained, links from several
  translation units, has no clashes with `using namespace std`, and rejects bad
  conversions such as `double` → `BhimInteger`.
* CI runs all of this on Linux (GCC and Clang; C++11, C++17 and C++20), with sanitizers,
  on 32-bit Linux, on macOS, and on Windows with MSVC.

## What's new in v2

* **Correct arithmetic everywhere**: signs, zero, leading zeros, big divisors and
  limb boundaries.
* **Fast algorithms**: base-10⁹ limbs, Karatsuba, Knuth D, Burnikel–Ziegler and
  binary-splitting factorials.
* **New operators**: `%`, `%=`, `<`, `<=`, `>`, `>=`, unary `-`/`+`. All operators work
  with temporaries, `const` objects and every integer type.
* **New functions**: `powModBhim`, `gcdBhim`, `lcmBhim`, `sqrtBhim`, `divModBhim`,
  `digitSumBhim`, `sortBhim(n, descending)`, `to<T>()`/`fits<T>()`, `toString()`,
  `digitCount()`, `sign()`, `isEven()`, `std::hash` support, the `_bhim` literal.
* **Exceptions instead of `exit(0)`**, plus a validating, failbit-aware `operator>>`.
* **A clean header**: no `using namespace std`, no macros, includes everything it needs,
  compiles warning-free under `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`.

### Bugs fixed from v1

| v1 behaviour | v2 |
|---|---|
| Didn't compile with Clang (the macOS default): variable-length arrays | Standard C++11 |
| Needed `<iostream>` to be included before it | Self-contained |
| `-5 * 3` gave `(5`; `-5 * -3` gave `7-5` | `-15`, `15` |
| `-100 / 3` gave `0`; `100 / -3` gave `0--` | `-33`, `-33` |
| Divisors wider than `long long` were silently clamped (`10^23 / 10^23 == 0`) | Any size |
| `x / 0` returned `0` | throws `std::domain_error` |
| `"10" - "010"` gave `-` | `0` |
| `"007" != 7`, `"-0" != 0`, `""` and `"-"` accepted as numbers | Normalized and validated |
| Invalid strings printed an error and called `exit(0)` (exit code 0 = "success") | throws `std::invalid_argument` |
| `to_Bhim("xyz")` and `cin >> n` stored garbage without checking | Validated |
| `maxBhim(5, 5)` crashed (a non-void function ran off its end) | `5` |
| `revBhim(-123)` terminated the program; `revBhim(120)` gave `021` | `-321`, `21` |
| `factBhim(-3)` returned `1`; `factBhim(30000)` overran a fixed 100,000-digit stack buffer | throws; any size |
| `powBhim(0, -1)` returned `9223372036854775807`; exponent `"00"` looped forever; linear-time exponentiation | throws; normalized; binary exponentiation |
| No `<`, `>`, `<=`, `>=`, `%` | Added |
| `const` objects and temporaries didn't compile with most operators/functions | Work everywhere |
| `BhimInteger(5L)` and `BhimInteger(5u)` didn't compile | Every integer type |
| `++x` returned a copy | Returns a reference |

## Migrating from v1

Most v1 code compiles unchanged, including `SampleCode.cpp`-style code, the static
`BhimInteger::absBhimInteger(...)` names and `to_Bhim`. The intentional changes:

1. **The header no longer does `using namespace std;`**. If your file relied on it, add
   `using namespace std;` (or `std::`) yourself, and include `<iostream>` if you use `cout`.
2. **Invalid input throws** `std::invalid_argument` instead of printing a message and exiting.
3. **`operator>>` reads like an `int`**: it stops at the first non-digit and sets failbit
   when there is no number. v1 read a whitespace-separated word without checking it.
4. **Values are normalized**: `BhimInteger("007")` prints `7`, and `revBhim(120)` is `21`.
5. **Undefined cases now throw**: `factBhim(-1)`, `powBhim(0, -1)` and division by zero.
6. The `absBhim`, `powBhim`, ... macros are now real functions, and the internal string
   helpers (`BhimInteger::add`, `subtract`, `multiply`, `division`, `power`, `factorial`,
   `removeZero`, `maxCompare`, `minCompare`) have been removed.
7. `countBhim` returns `std::size_t` instead of `int`.

v1 is still available at the [`v1.0.0`](https://github.com/kothariji/BhimIntegers/tree/v1.0.0) tag.

## Authors

Dhruv Kothari, Nishant Handge, Tanuj Mehta, and contributors.

## License

[MIT](LICENSE)
