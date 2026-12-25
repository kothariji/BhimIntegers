// Checks BhimInteger against reference vectors produced by gen_vectors.py (Python big ints).
//   python3 gen_vectors.py vectors.txt && ./test_vectors vectors.txt
#include "../BhimInteger.h"

#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: " << argv[0] << " vectors.txt\n";
        return 2;
    }
    std::ifstream in(argv[1]);
    if (!in) {
        std::cerr << "cannot open " << argv[1] << "\n";
        return 2;
    }
    std::map<std::string, std::size_t> passed, failed;
    std::string line;
    std::size_t lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (line.empty()) continue;
        std::istringstream ls(line);
        std::string op;
        std::vector<std::string> args;
        ls >> op;
        for (std::string tok; ls >> tok;) args.push_back(tok);
        const std::string expected = args.back();
        args.pop_back();
        std::vector<BhimInteger> v(args.begin(), args.end());

        std::string got;
        try {
            if (op == "add") got = (v[0] + v[1]).toString();
            else if (op == "sub") got = (v[0] - v[1]).toString();
            else if (op == "mul") got = (v[0] * v[1]).toString();
            else if (op == "div") got = (v[0] / v[1]).toString();
            else if (op == "mod") got = (v[0] % v[1]).toString();
            else if (op == "cmp") got = std::to_string(BhimInteger::compare(v[0], v[1]));
            else if (op == "pow") got = powBhim(v[0], v[1]).toString();
            else if (op == "powmod") got = powModBhim(v[0], v[1], v[2]).toString();
            else if (op == "gcd") got = gcdBhim(v[0], v[1]).toString();
            else if (op == "isqrt") got = sqrtBhim(v[0]).toString();
            else if (op == "fact") got = factBhim(v[0]).toString();
            else {
                std::cerr << "line " << lineNo << ": unknown op " << op << "\n";
                return 2;
            }
        } catch (const std::exception& e) {
            got = std::string("exception: ") + e.what();
        }
        if (got == expected) {
            ++passed[op];
        } else {
            if (++failed[op] <= 3)
                std::cerr << "FAIL line " << lineNo << " (" << op << ")\n  got:      " << got.substr(0, 120)
                          << "\n  expected: " << expected.substr(0, 120) << "\n";
        }
    }
    std::size_t total = 0, bad = 0;
    for (std::map<std::string, std::size_t>::const_iterator it = passed.begin(); it != passed.end(); ++it) total += it->second;
    for (std::map<std::string, std::size_t>::const_iterator it = failed.begin(); it != failed.end(); ++it) bad += it->second;
    std::cout << "vectors: " << total << "/" << (total + bad) << " passed";
    for (std::map<std::string, std::size_t>::const_iterator it = passed.begin(); it != passed.end(); ++it)
        std::cout << "  " << it->first << "=" << it->second;
    std::cout << "\n";
    return bad == 0 && total > 0 ? 0 : 1;
}
