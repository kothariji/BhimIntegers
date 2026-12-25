#!/usr/bin/env python3
"""Generate reference test vectors for BhimInteger using Python's exact integers.

Usage: python3 gen_vectors.py [output_path] [seed]

Each output line is:  <op> <operand>... <expected>
Division/modulo use C++ semantics (truncation toward zero).
"""
import math
import random
import sys

if hasattr(sys, "set_int_max_str_digits"):
    sys.set_int_max_str_digits(0)


def trunc_divmod(a, b):
    q = abs(a) // abs(b)
    if (a < 0) != (b < 0):
        q = -q
    return q, a - q * b


def rand_int(rng, max_digits, signed=True):
    kind = rng.random()
    n = rng.randint(1, max_digits)
    if kind < 0.1:
        v = 10 ** n - 1                      # all nines: maximal carries
    elif kind < 0.2:
        v = 10 ** n                          # power of ten: long borrows
    elif kind < 0.3:
        v = (10 ** 9) ** rng.randint(1, max(1, n // 9)) * rng.randint(1, 10 ** 9 - 1)  # sparse limbs
    elif kind < 0.35:
        v = rng.randint(0, 20)
    else:
        v = rng.randint(10 ** (n - 1), 10 ** n - 1)
    if signed and rng.random() < 0.5:
        v = -v
    return v


def main():
    out_path = sys.argv[1] if len(sys.argv) > 1 else "vectors.txt"
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 2026
    rng = random.Random(seed)
    lines = []

    def emit(*parts):
        lines.append(" ".join(str(p) for p in parts))

    # Sizes chosen to cover schoolbook, Karatsuba (>= 40 limbs = 360 digits), unbalanced
    # products and deep recursion.
    for max_digits, count in ((30, 3000), (400, 800), (3000, 150), (20000, 12)):
        for _ in range(count):
            a, b = rand_int(rng, max_digits), rand_int(rng, max_digits)
            if rng.random() < 0.2:  # unbalanced operand sizes
                b = rand_int(rng, max(1, max_digits // 20))
            emit("add", a, b, a + b)
            emit("sub", a, b, a - b)
            emit("mul", a, b, a * b)
            emit("cmp", a, b, (a > b) - (a < b))
            if b != 0:
                q, r = trunc_divmod(a, b)
                emit("div", a, b, q)
                emit("mod", a, b, r)

    # Division where the quotient and divisor are both long (the Knuth D main loop).
    for _ in range(400):
        b = rand_int(rng, 2000)
        if b == 0:
            b = 7
        q = rand_int(rng, 2000)
        r = rng.randint(0, abs(b) - 1) * (1 if rng.random() < 0.5 else -1)
        a = q * b + r
        if a != 0 and r != 0 and (r < 0) != (a < 0):
            continue  # keep only cases where r is the C++ remainder
        qq, rr = trunc_divmod(a, b)
        emit("div", a, b, qq)
        emit("mod", a, b, rr)

    for _ in range(150):
        base = rand_int(rng, 40)
        e = rng.randint(0, 300)
        emit("pow", base, e, base ** e)

    for _ in range(150):
        base = rand_int(rng, 80)
        e = rand_int(rng, 60, signed=False)
        m = rand_int(rng, 70)
        if m == 0:
            continue
        emit("powmod", base, e, m, pow(base, e, abs(m)))

    for _ in range(300):
        a, b = rand_int(rng, 300), rand_int(rng, 300)
        c = rand_int(rng, 100, signed=False) + 1
        emit("gcd", a * c, b * c, math.gcd(a * c, b * c))

    for _ in range(300):
        n = rand_int(rng, 3000, signed=False)
        emit("isqrt", n, math.isqrt(n))

    for n in list(range(0, 60)) + [rng.randint(60, 3000) for _ in range(25)]:
        emit("fact", n, math.factorial(n))

    with open(out_path, "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"wrote {len(lines)} vectors to {out_path}")


if __name__ == "__main__":
    main()
