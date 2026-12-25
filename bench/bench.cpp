// Micro-benchmarks. Uses only API that v1 also had, so the same file can time both:
//   make bench
//   g++ -std=c++17 -O2 -DBHIM_HEADER='"path/to/old/BhimInteger.h"' bench/bench.cpp
#ifndef BHIM_HEADER
#define BHIM_HEADER "../BhimInteger.h"
#endif
#include <iostream>
#include BHIM_HEADER

#include <chrono>
#include <cstdio>
#include <functional>
#include <random>
#include <sstream>
#include <string>

static std::string digits(std::size_t n, unsigned seed) {
    std::mt19937 g(seed);
    std::string s(1, static_cast<char>('1' + g() % 9));
    while (s.size() < n) s.push_back(static_cast<char>('0' + g() % 10));
    return s;
}

static std::string show(const BhimInteger& x) {
    std::ostringstream os;
    os << x;
    return os.str();
}

static void bench(const char* name, const std::function<std::size_t()>& fn) {
    const auto t0 = std::chrono::steady_clock::now();
    int reps = 0;
    std::size_t sink = 0;
    double elapsed = 0;
    do {
        sink += fn();
        ++reps;
        elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    } while (elapsed < 300 && reps < 1000);
    std::printf("%-34s %12.3f ms   (checksum %zu)\n", name, elapsed / reps, sink / static_cast<std::size_t>(reps));
}

int main() {
    const std::string d1k = digits(1000, 1), d1kb = digits(1000, 2);
    const std::string d10k = digits(10000, 3), d10kb = digits(10000, 4);
    const std::string d100k = digits(100000, 5), d100kb = digits(100000, 6);
    const std::string d20k = digits(20000, 7);

    bench("parse + print, 100k digits", [&] { return show(BhimInteger(d100k)).size(); });
    bench("add, 100k + 100k digits", [&] {
        BhimInteger a(d100k), b(d100kb);
        return show(a + b).size();
    });
    bench("multiply, 1k x 1k digits", [&] {
        BhimInteger a(d1k), b(d1kb);
        return show(a * b).size();
    });
    bench("multiply, 10k x 10k digits", [&] {
        BhimInteger a(d10k), b(d10kb);
        return show(a * b).size();
    });
    bench("divide, 20k digits / int", [&] {
        BhimInteger a(d20k);
        return show(a / 987654321).size();
    });
    bench("divide, 20k / 10k digits", [&] {
        BhimInteger a(d20k), b(d10k);
        return show(a / b).size();
    });
    bench("factorial(3000)", [&] { return show(factBhim(3000)).size(); });
    bench("pow(7, 5000)", [&] {
        BhimInteger b(7), e(5000);
        return show(powBhim(b, e)).size();
    });
    return 0;
}
