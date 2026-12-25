# Changelog

## 2.0.0 — 2026-12-25

A rewrite of `BhimInteger.h`. Every function is correct for negative numbers, zero, leading
zeros and arbitrarily large operands, and the large operations are much faster. Most v1
code compiles unchanged; see "Breaking changes".

### Fixed
- The header did not compile with Clang (initialized variable-length arrays) and needed
  `<iostream>` to be included first.
- Multiplication ignored signs: `-5 * 3` gave `(5` and `-5 * -3` gave `7-5`.
- Division ignored signs (`-100 / 3` gave `0`, `100 / -3` gave `0--`) and silently clamped
  divisors wider than `long long` (`10^23 / 10^23` gave `0`). Division by zero returned `0`.
- Subtraction of equal values written differently (`"10" - "010"`) gave `-`.
- No normalization: `"007" != 7`, `"-0" != 0`; `""` and `"-"` were accepted as numbers.
- Invalid input printed a message and called `exit(0)`, reporting success to the shell.
- `to_Bhim(string)` and `operator>>` stored unvalidated text.
- `maxBhim`/`minBhim` on equal values reached the end of a non-void function and crashed.
- `revBhim` of a negative number terminated the program; `revBhim(120)` gave `021`.
- `factBhim` of a negative returned `1`; `factBhim(n)` for n above ~25,000 overran a
  fixed-size stack buffer.
- `powBhim(0, -1)` returned `9223372036854775807` (undefined behaviour); an exponent of
  `"00"` looped forever; exponentiation took linear time in the exponent.
- `BhimInteger(5L)`/`BhimInteger(5u)` didn't compile; neither did operators and
  functions called on `const` objects or temporaries.
- Pre-increment/decrement returned a copy instead of a reference.

### Added
- Operators `%`, `%=`, `<`, `<=`, `>`, `>=`, unary `-` and `+`. All operators accept any mix of
  `BhimInteger`, built-in integers and strings.
- `powModBhim`, `gcdBhim`, `lcmBhim`, `sqrtBhim`, `divModBhim`, `digitSumBhim`,
  `sortBhim(n, descending)`.
- `toString()`, `to_string(n)`, `to<T>()`, `fits<T>()`, `toLongLong()`, `digitCount()`,
  `sign()`, `isZero()`, `isNegative()`, `isPositive()`, `isEven()`, `isOdd()`,
  `negate()`, `swap`, `explicit operator bool`, `BhimInteger::compare`,
  `BhimInteger::isValid`, `BhimInteger::tryParse`.
- `std::hash<BhimInteger>`, the `_bhim` literal, `namespace bhim`, and
  `BHIM_NO_GLOBAL_NAMES` to opt out of the global names.
- Constructors for every built-in integer type, including `unsigned long long` and
  `long long` min/max.
- `operator<<` honours `std::showpos`, width and fill.
- A test suite (unit, property, fuzz against `__int128`, Python reference vectors,
  compile checks), benchmarks, a Makefile and CI on Linux, macOS and Windows.

### Changed (performance)
- Base-10⁹ limbs instead of decimal strings.
- Karatsuba multiplication (411× faster at 10k × 10k digits).
- Knuth Algorithm D division, plus Burnikel–Ziegler recursion for huge operands.
- Binary exponentiation (756× faster for `pow(7, 5000)`) and binary-splitting factorial
  (56× faster for `3000!`).

### Breaking changes
- The header no longer injects `using namespace std;`.
- Invalid input throws `std::invalid_argument` instead of calling `exit(0)`.
- `operator>>` parses like a built-in integer and sets failbit on bad input.
- Values are normalized (no leading zeros, no negative zero).
- `factBhim(negative)`, `powBhim(0, negative)` and division by zero throw.
- The macros became functions; the internal string helpers (`add`, `subtract`, `multiply`,
  `division`, `power`, `factorial`, `removeZero`, `maxCompare`, `minCompare`) were removed.
- `countBhim` returns `std::size_t`.

## 1.0.0

The original string-based implementation (available at the `v1.0.0` tag).
