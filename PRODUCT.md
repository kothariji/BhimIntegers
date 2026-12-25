# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Stack

Library: a single C++11 header, `BhimInteger.h`.
Docs site: static site generator, user's choice. Astro (static output) in `site/`, deployed to GitHub Pages by GitHub Actions. No custom domain for now; a later move to kothariji.in is possible but not decided.

## Users

Primary: competitive programmers and CS students. They paste one header into a contest solution or practice file when the numbers outgrow `long long`: factorials, huge powers, modular exponentiation, exact big results. They read the docs in a hurry, often mid-contest or while practicing. They want the include line, the one function they need, and confidence that it is correct and fast enough.

## Product Purpose

BhimIntegers gives C++ an arbitrary-precision signed integer type that you get by including a single header. Success: a reader goes from landing on the docs to working code in under a minute, and trusts the result without testing it themselves.

## Positioning

One header with no dependencies, which compiles on GCC, Clang and MSVC from C++11 up and drops into an online judge unchanged. v2 is a correctness-first rewrite of the original string-based v1. Errors are exceptions, never `exit(0)`, and division truncates exactly like `int`. It is backed by about 1.66M test checks and Python-verified vectors, and by real algorithms (Karatsuba, Knuth D, Burnikel–Ziegler) that make large operations up to ~750× faster than v1.

## Operating Context

Used in contest IDEs, online judges (single-file submissions), and practice notebooks. Readers copy code snippets directly. API names keep the v1 `...Bhim` style (`powBhim`, `factBhim`, `gcdBhim`, `powModBhim`), and the v1 static names still work.

## Capabilities and Constraints

- Operators: `+ - * / %`, compound assignment, `++/--`, all comparisons, with any mix of BhimInteger, built-in integers and numeric strings.
- Functions: abs, max/min, powBhim, powModBhim, factBhim, gcdBhim, lcmBhim, sqrtBhim, divModBhim, digit utilities (rev, count, erase, isPali, sort, digitSum), checked `to<T>()`/`fits<T>()`, streams, `_bhim` literal, std::hash.
- Semantics: truncating division, normalized values; throws invalid_argument, domain_error or overflow_error.
- Version 2.0.0; v1 preserved at tag `v1.0.0`.

## Brand Commitments

- Name: BhimIntegers (repo) / `BhimInteger` (type). Authors: Dhruv Kothari, Nishant Handge, Tanuj Mehta. MIT license.
- The user asked for a new logo and banner (replacing `Bhim Integers.jpg`), and wants it clean and simple, feeling like a library, with "a bit of UI".

## Evidence on Hand

- Benchmarks measured on an Apple M4 with `g++ -O2` (README Performance table, `bench/bench.cpp`).
- Test counts: 1,657,114 checks in `tests/test_main.cpp`; 25,150 Python reference vectors.
- No testimonials, user counts or adoption claims exist. Do not invent any.

## Product Principles

1. Copy-paste to working code fast: the include line and real examples come first.
2. Correctness is the feature: state semantics and errors plainly.
3. Back speed claims with measured numbers; never use vague superlatives.
4. One header, no ceremony: the docs should feel as light as the library.
