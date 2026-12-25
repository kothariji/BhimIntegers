// BhimInteger v2 sample. Build: c++ -std=c++11 SampleCode.cpp -o sample && ./sample
#include <iostream>
#include "BhimInteger.h"
using namespace std;

int main()
{
    /******** declaration of variables *********/
    BhimInteger n1;                                             // 0
    BhimInteger n2(123);                                        // any built-in integer type
    BhimInteger n3(1234567898765432LL);
    BhimInteger n4("7832467326423873423435");                   // decimal string
    BhimInteger n5(n3);                                         // copy
    BhimInteger n10 = 123456789012345678901234567890_bhim;      // literal (new in v2)

    /******** converting to BhimInteger *********/
    int num1 = -321;
    long long int num2 = -9876543219876543;
    string str1 = "-2112321321321312421534365777";
    BhimInteger n6 = to_Bhim(num1);
    BhimInteger n7 = to_Bhim(num2);
    BhimInteger n8 = to_Bhim(str1);

    /******** user input *********/
    BhimInteger n9;
    cout << "Enter the value for n9: ";
    if (!(cin >> n9)) {                                         // invalid input sets failbit
        n9 = BhimInteger("12345654321");
        cout << "(no valid number read, using " << n9 << ")";
    }
    cout << endl;

    cout << "n1: " << n1 << endl;
    cout << "n2: " << n2 << endl;
    cout << "n3: " << n3 << endl;
    cout << "n4: " << n4 << endl;
    cout << "n5: " << n5 << endl;
    cout << "n6: " << n6 << endl;
    cout << "n7: " << n7 << endl;
    cout << "n8: " << n8 << endl;
    cout << "n10: " << n10 << endl;

    /******** arithmetic *********/
    cout << "Addition: " << n1 + n2 << endl;
    cout << "Subtraction: " << n2 - n1 << endl;
    cout << "Multiplication: " << n1 * n2 << endl;
    cout << "Division: " << n4 / n2 << endl;
    cout << "Modulo: " << n4 % n2 << endl;

    cout << "n2 + 5: " << n2 + 5 << endl;
    cout << "n2 - 5: " << n2 - 5 << endl;
    cout << "n2 * 5: " << n2 * 5 << endl;
    cout << "n2 / 5: " << n2 / 5 << endl;

    cout << "5 + n2: " << 5 + n2 << endl;
    cout << "5 - n2: " << 5 - n2 << endl;
    cout << "5 * n2: " << 5 * n2 << endl;
    cout << "5 / n2: " << 5 / n2 << endl;

    cout << "n6 * n7 (signs work): " << n6 * n7 << endl;
    cout << "n8 / n6 (truncates like int): " << n8 / n6 << endl;

    /******** increment / decrement *********/
    cout << "PreIncrement: " << ++n2 << endl;
    cout << "PreDecrement: " << --n2 << endl;
    cout << "PostIncrement: " << n2++ << endl;
    cout << "PostDecrement: " << n2-- << endl;

    /******** comparison *********/
    cout << boolalpha;
    cout << "n3 != n5: " << (n3 != n5) << endl;
    cout << "n3 == n5: " << (n3 == n5) << endl;
    cout << "n7 < n6: " << (n7 < n6) << endl;
    cout << "n4 >= n10: " << (n4 >= n10) << endl;

    /******** compound assignment *********/
    n3 += n2; cout << "n3 += n2: " << n3 << endl;
    n3 -= n2; cout << "n3 -= n2: " << n3 << endl;
    n3 *= n2; cout << "n3 *= n2: " << n3 << endl;
    n3 /= n2; cout << "n3 /= n2: " << n3 << endl;
    n3 %= n2; cout << "n3 %= n2: " << n3 << endl;

    /******** functions *********/
    cout << "Maximum: " << maxBhim(n1, n2) << endl;
    cout << "Minimum: " << minBhim(n1, n2) << endl;
    cout << "absolute: " << absBhim(n6) << " " << absBhim(n2) << endl;
    cout << "Factorial: " << factBhim(n1) << " " << factBhim(25) << endl;
    cout << "Reverse: " << revBhim(n7) << endl;
    cout << "Counting the occurrences of 6: " << countBhim(n9, 6) << endl;
    cout << "Erasing all occurrences of 4: " << eraseBhim(n9, 4) << endl;
    cout << "isPaliBhim: " << isPaliBhim(n9) << endl;
    cout << "sorting the digits: " << sortBhim(n9) << " / descending " << sortBhim(n9, true) << endl;
    cout << "power 2^200: " << powBhim(2, 200) << endl;

    /******** new in v2 *********/
    auto qr = divModBhim(n8, 1000);
    cout << "divMod(n8, 1000): " << qr.first << " r " << qr.second << endl;
    cout << "gcd / lcm (84, 36): " << gcdBhim(84, 36) << " / " << lcmBhim(84, 36) << endl;
    cout << "sqrt(n4): " << sqrtBhim(n4) << endl;
    cout << "3^1000 mod 1000000007: " << powModBhim(3, 1000, 1000000007) << endl;
    cout << "digits of 1000!: " << factBhim(1000).digitCount() << endl;
    cout << "digit sum of 2^1000: " << digitSumBhim(powBhim(2, 1000)) << endl;
    cout << "n7 fits in long long: " << n7.fits<long long>() << " -> " << n7.toLongLong() << endl;

    try {
        BhimInteger bad("12a");
    } catch (const invalid_argument& e) {
        cout << "bad input is an exception, not exit(0): " << e.what() << endl;
    }
    try {
        cout << n4 / n1 << endl;
    } catch (const domain_error& e) {
        cout << "division by zero: " << e.what() << endl;
    }
    return 0;
}
