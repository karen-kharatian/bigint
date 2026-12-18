# bigint

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![Static Badge](https://img.shields.io/badge/C%2B%2B-17-blue?)](https://isocpp.org/)


## Simple C++ Library for Large Integers and Fractions

**bigint** is a lightweight C++ library for working with arbitrarily large integers and exact fractions. It is designed with simplicity in mind: one header, one implementation file, no dependencies.

## Features
- Arbitrarily large integers (`BigInt`), limited only by available memory
- Exact rational numbers (`BigFrac`), always kept in lowest terms
- Fast: numbers are stored in base 10^9 limbs, with Karatsuba multiplication, Knuth long division, Lehmer's GCD and sieve-based binomial coefficients
- Natural syntax: all the usual operators, plus Mathematica-style named functions (`Factorial`, `GCD`, `Fibonacci`, ...)
- Implicit conversion from built-in integer types (`BigInt x = 42;`) and explicit, range-checked conversion back (`static_cast<long long>(x)`, `static_cast<double>(x)`)
- Mixed arithmetic and comparisons between `BigFrac` and integers (`x + 1`, `2 * x`, `x < 5`)
- Number theory: `IsPrime` (Miller-Rabin), `ExtendedGCD`, `ModInverse`, `PowMod`, `GCD`, `LCM`
- Clear error handling with standard exceptions
- Minimalistic and easy to integrate, no external dependencies, no global state
- 60 functions

## Table of Contents

- [Features](#features)
- [Usage](#usage)
- [Documentation](#documentation)
  - [Declaring and Initializing Variables](#declaring-and-initializing-variables)
  - [Printing and Reading BigInt and BigFrac](#printing-and-reading-bigint-and-bigfrac)
  - [Getting the values of member variables](#getting-the-values-of-member-variables)
    - [Example](#example)
  - [Converting to built-in types](#converting-to-built-in-types)
  - [Overloaded operators for basic operations](#overloaded-operators-for-basic-operations)
    - [Things to know](#things-to-know)
  - [BigInt Functions](#bigint-functions)
    - [Basic operations](#basic-operations): [Add](#add-) · [Subtract](#subtract--) · [Minus](#minus--) · [Multiply](#multiply-) · [Divide](#divide-) · [Remainder](#remainder-) · [Pow](#pow-)
    - [Division helpers](#division-helpers): [DivMod](#divmod) · [Mod](#mod) · [PowMod](#powmod)
    - [Advanced operations](#advanced-operations): [Abs](#abs) · [Factorial](#factorial) · [GCD](#gcd) · [LCM](#lcm) · [ISqrt](#isqrt) · [Fibonacci](#fibonacci) · [Binomial](#binomial) · [EvenQ](#evenq) · [OddQ](#oddq) · [IntegerLength](#integerlength) · [Approx](#approx)
    - [Number theory](#number-theory): [IsPrime](#isprime) · [ExtendedGCD](#extendedgcd) · [ModInverse](#modinverse)
    - [Comparison of numbers](#comparison-of-numbers): [EqualQ](#equalq-) · [NotEqualQ](#notequalq-) · [GreaterQ](#greaterq-) · [LessQ](#lessq-) · [GreaterEqualQ](#greaterequalq-) · [LessEqualQ](#lessequalq-)
  - [BigFrac Functions](#bigfrac-functions)
    - [Basic operations](#basic-operations-1): [Add](#add--1) · [Subtract](#subtract---1) · [Minus](#minus---1) · [Multiply](#multiply--1) · [Divide](#divide--1) · [Pow](#pow--1)
    - [Advanced operations](#advanced-operations-1): [Abs](#abs-1) · [Harmonic](#harmonic) · [Floor](#floor) · [Ceiling](#ceiling) · [Truncate](#truncate) · [Round](#round) · [Approx](#approx-1)
    - [Comparison of fractions](#comparison-of-fractions): [EqualQ](#equalq--1) · [NotEqualQ](#notequalq--1) · [GreaterQ](#greaterq--1) · [LessQ](#lessq--1) · [GreaterEqualQ](#greaterequalq--1) · [LessEqualQ](#lessequalq--1)
  - [Error Handling](#error-handling)
  - [Performance](#performance)
- [License](#license)

## Usage
Copy `bigint.h` and `bigint.cpp` into your project, include the header and compile both files with a C++17 (or newer) compiler.

Quick start:

``` c++
#include <iostream>
#include "bigint.h"

int main()
{
    BigInt f = Factorial(50);
    std::cout << "50! = " << f << '\n';              // 50! = 30414093201713378043612608166064768844377641568960512000000000000
    std::cout << "digits: " << IntegerLength(f) << '\n'; // digits: 65

    BigFrac h = Harmonic(10);
    std::cout << "H(10) = " << h << '\n';            // H(10) = 7381 / 2520
    std::cout << "approx: " << Approx(h) << '\n';    // approx: 2.928968253968254 x 10 ^ 0
}
```

# Documentation
## Declaring and Initializing Variables

A `BigInt` can be created from a decimal string or from any built-in integer type. Strings may have an optional sign (`+` or `-`) and leading zeros, which are normalized away. Constructors that take strings are `explicit`, so a string literal cannot silently turn into a number; use direct initialization, the `_bi` literal, or assignment.

``` c++
#include <string>
#include "bigint.h"

int main()
{
    BigInt a("1");
    BigInt b{"2"};                    // uniform initialization
    BigInt c(-3);                     // from any integer type
    BigInt d = 4;                     // implicit conversion from an integer
    BigInt e = 12345678901234567890ull;
    BigInt f("-000123");              // -123, leading zeros are removed
    BigInt g;                         // 0
    BigInt h = 123456789012345678901234567890_bi;   // user-defined literal
    BigInt i = "-42"_bi;              // the string form of the literal works too
    std::string s{"5"};
    BigInt j(s);                      // from std::string
    const char* p = "6";
    BigInt k(p);                      // from const char*
    BigInt l(a);                      // copy constructor

    BigInt m;
    m = "7";                          // assignment from a string literal
    m = s;                            // assignment from std::string
    m = 8;                            // assignment from an integer

    BigFrac n(a, b);                  // 1/2
    BigFrac o(c, d);                  // -3/4
    BigFrac q(BigInt("1"), BigInt("3")); // 1/3
    BigFrac r(5, 15);                 // 1/3, automatically simplified
    BigFrac t(1, -2);                 // -1/2, the sign always moves to the numerator
    BigFrac u(BigInt(7));             // 7/1, a fraction from a single integer
    BigFrac v;                        // 0/1
}
```

A `BigFrac` is always stored in lowest terms with a positive denominator, and zero is always `0/1`. Creating a fraction with a zero denominator throws `std::runtime_error`.

Passing a string that is not an integer (empty, `"-"`, `"12a"`, `"1.5"`, ...) throws `std::invalid_argument`. If a constructor or an assignment throws, the target object is left unchanged.

## Printing and Reading BigInt and BigFrac
``` c++
#include <iostream>
#include <sstream>
#include "bigint.h"

int main()
{
    BigInt a("42");
    std::cout << a << std::endl;              // 42
    BigFrac c(-1, 2);
    std::cout << c << std::endl;              // -1 / 2
    std::cout << BigInt("100") << std::endl;  // 100
    std::cout << BigFrac(2, 7) << std::endl;  // 2 / 7
    std::cout << BigFrac(6, 3) << std::endl;  // 2 (whole numbers are printed without " / 1")

    std::istringstream in("-00042 foo");
    BigInt x;
    in >> x;                                  // reads one whitespace-separated token
    std::cout << x << std::endl;              // -42
}
```
If the token read by `operator>>` is not a valid integer, the stream's `failbit` is set and the value is left unchanged.

A `BigFrac` whose value is a whole number is printed as just the numerator (`2`, not `2 / 1`); `BigFrac::to_string()` follows the same rule.

## Getting the values of member variables
```c++
std::string get_value() const   // decimal digits of the magnitude, without the sign
```
```c++
std::string to_string() const   // decimal digits with a leading '-' if negative
```
```c++
bool get_sign() const           // true if the number is negative
```
```c++
bool is_zero() const
```
```c++
const BigInt& get_numerator() const
```
```c++
const BigInt& get_denominator() const
```
```c++
bool is_integer() const         // BigFrac only: true if the denominator is 1
```
```c++
std::string to_string() const   // BigFrac: "n" for whole numbers, otherwise "n / d"
```
### Example
``` c++
#include <iostream>
#include <string>
#include "bigint.h"

int main()
{
    BigInt a("-42");
    std::string value = a.get_value();  // value = "42"
    std::string text = a.to_string();   // text = "-42"
    bool sign = a.get_sign();           // sign = true
    bool zero = a.is_zero();            // zero = false

    BigFrac b(3, 7);
    BigInt num = b.get_numerator();     // num = 3
    BigInt den = b.get_denominator();   // den = 7
    bool whole = b.is_integer();        // whole = false
    std::string frac = b.to_string();   // frac = "3 / 7"

    std::cout << value << ' ' << text << ' ' << sign << ' ' << zero << ' ' << num << ' ' << den << '\n';
}
```
Note that `get_value()` and `to_string()` build a new string on every call (the number itself is not stored as text), so store the result if you need it more than once.

## Converting to built-in types
Conversions out of `BigInt` are always `explicit`. Integer conversions are range-checked: if the value does not fit in the target type, `std::overflow_error` is thrown instead of silently wrapping around. Use `fits<T>()` to test first.

``` c++
#include <iostream>
#include <stdexcept>
#include "bigint.h"

int main()
{
    BigInt a("123456789012345678901234567890");
    BigInt b(-42);

    std::cout << a.fits<long long>() << '\n';          // 0
    std::cout << b.fits<long long>() << '\n';          // 1
    std::cout << b.fits<unsigned>() << '\n';           // 0, a negative number never fits an unsigned type

    long long v = static_cast<long long>(b);           // -42
    unsigned long long u = static_cast<unsigned long long>(BigInt("18446744073709551615"));   // the maximum value fits

    try
    {
        int i = static_cast<int>(a);                   // does not fit
    }
    catch (const std::overflow_error& e)
    {
        std::cout << e.what() << '\n';
    }

    double d = static_cast<double>(a);                 // 1.2345678901234568e+29
    double e = a.to_double();                          // the same thing, as a named function
    double f = static_cast<double>(BigFrac(1, 3));     // 0.3333333333333333
}
```
`to_double()` is accurate to within a few units in the last place (it is not guaranteed to be correctly rounded) and returns plus or minus infinity if the magnitude is too large for a `double`. `BigFrac` has the same `to_double()` and `explicit operator double`; it works for fractions of any size, even when the numerator and the denominator are both far beyond the range of a `double`.

## Overloaded operators for basic operations
Operators `+`, `-` (both binary and unary), `*`, `/`, `%`, and `^` are overloaded for convenience. However, alternative representations are also provided: `Add`, `Subtract`, `Minus`, `Multiply`, `Divide`, `Remainder`, and `Pow`.

| Operators | `BigInt` | `BigFrac` |
|---|---|---|
| `+` `-` `*` `/` | yes | yes |
| `%` | yes | no |
| `^` (integer exponent, `int`) | yes | yes (negative exponents allowed) |
| unary `-` | yes | yes |
| unary `+` | yes | no |
| `+=` `-=` `*=` `/=` `^=` | yes | yes |
| `%=` | yes | no |
| `++` `--` (prefix and postfix) | yes | no |
| `==` `!=` `<` `>` `<=` `>=` | yes | yes |
| `<<` (output) | yes | yes |
| `>>` (input) | yes | no |
| mixed with an integer or `BigInt`: `+` `-` `*` `/`, `==` `!=` `<` `>` `<=` `>=`, `+=` `-=` `*=` `/=` | (implicit conversion) | yes |

Because `BigInt` converts implicitly from integers, mixed expressions such as `x + 1`, `2 * x` or `x == 0` work as expected. `BigFrac` can be mixed with built-in integers and with `BigInt` in the same way, with the integer on either side:

``` c++
BigFrac h(3, 4);
std::cout << h + 1 << '\n';        // 7 / 4
std::cout << 2 * h << '\n';        // 3 / 2
std::cout << 1 - h << '\n';        // 1 / 4
std::cout << 3 / h << '\n';        // 4
std::cout << (h < 1) << '\n';      // 1
h += BigInt(2);                    // h is now 11 / 4
h *= 4;                            // h is now 11
```
A `BigFrac` itself is still created with an explicit constructor, so `BigFrac f = 1;` does not compile; write `BigFrac f(1);`. Dividing by an integer zero throws `std::runtime_error`, just like dividing by a zero fraction.

``` c++
#include <iostream>
#include "bigint.h"

int main()
{
    BigInt a("100000000000000000000"), b = 3;
    std::cout << a + b << '\n';   // 100000000000000000003
    std::cout << a - b << '\n';   // 99999999999999999997
    std::cout << a * b << '\n';   // 300000000000000000000
    std::cout << a / b << '\n';   // 33333333333333333333
    std::cout << a % b << '\n';   // 1
    std::cout << (b ^ 40) << '\n';// 12157665459056928801

    BigFrac x(1, 2), y(1, 3);
    std::cout << x + y << '\n';   // 5 / 6
    std::cout << x - y << '\n';   // 1 / 6
    std::cout << x * y << '\n';   // 1 / 6
    std::cout << x / y << '\n';   // 3 / 2
    std::cout << (x > y) << '\n'; // 1
}
```

### Things to know
- **Division truncates toward zero** (like built-in C++ integers), and the remainder takes the sign of the dividend: `-7 / 2 == -3` and `-7 % 2 == -1`. Use [`Mod`](#mod) if you need a remainder that follows the sign of the modulus.
- **Operator precedence of `^`.** In C++ the `^` operator has lower precedence than `+`, `-`, `*` and comparisons, so `a + b ^ 2` means `(a + b) ^ 2`. Always use parentheses, or the `Pow` function.

  ``` c++
  BigInt s = (BigInt(2) + BigInt(3)) ^ 2;   // 25
  BigInt t = BigInt(2) + (BigInt(3) ^ 2);   // 11
  ```
- There is no negative zero: `-BigInt(0)`, `BigInt(-1) / BigInt(2)` and `BigInt(-6) % BigInt(3)` are all plain `0`.
- Compound assignments with the same object on both sides (`x += x`, `x -= x`, `x *= x`) are safe.

## BigInt Functions
### Basic operations
#### Add +
```c++
BigInt Add(const BigInt& x, const BigInt& y)
```
#### Subtract -
```c++
BigInt Subtract(const BigInt&, const BigInt&)
```
#### Minus -
```c++
BigInt Minus(const BigInt&)
```
#### Multiply *
Uses schoolbook multiplication for small numbers and Karatsuba multiplication for large ones (from about 360 digits).
```c++
BigInt Multiply(const BigInt&, const BigInt&)
```
#### Divide /
Truncates toward zero. Throws `std::runtime_error` if the divisor is zero.
```c++
BigInt Divide(const BigInt&, const BigInt&)
```
#### Remainder %
The result has the sign of the dividend. Throws `std::runtime_error` if the divisor is zero.
```c++
BigInt Remainder(const BigInt&, const BigInt&)
```
#### Pow ^
Square-and-multiply, so it needs only about log2(exponent) multiplications. Throws `std::domain_error` for a negative exponent and for `0^0`.
```c++
BigInt Pow(const BigInt&, const int)
```
### Division helpers
#### DivMod
Computes the quotient and the remainder in a single pass (the same results as `/` and `%`).
```c++
std::pair<BigInt, BigInt> DivMod(const BigInt&, const BigInt&)
```
``` c++
auto [q, r] = DivMod(BigInt(-7), BigInt(2));   // q = -3, r = -1
```
#### Mod
Floored modulus: the result is zero or has the same sign as the modulus (this matches Mathematica's `Mod`). Throws `std::runtime_error` if the modulus is zero.
```c++
BigInt Mod(const BigInt&, const BigInt&)
```
``` c++
Mod(BigInt(-7), BigInt(3));   // 2
Mod(BigInt(7), BigInt(-3));   // -2
```
#### PowMod
Computes `(base ^ exp) mod m` without ever building the huge intermediate power. Requires `exp >= 0` and `m > 0`, otherwise throws `std::domain_error`. The result is in the range `[0, m)`.
```c++
BigInt PowMod(const BigInt& base, const BigInt& exp, const BigInt& m)
```
``` c++
PowMod(2, 100, 1000000007);   // 976371285
```
### Advanced operations
#### Abs
```c++
BigInt Abs(const BigInt&)
```
#### Factorial
Uses a balanced product tree, so it benefits from fast multiplication. Throws `std::domain_error` for a negative argument.
```c++
BigInt Factorial(const int)
```
``` c++
Factorial(25);   // 15511210043330985984000000
```
#### GCD
Greatest common divisor, always non-negative. `GCD(0, 0)` is `0`. Uses Lehmer's algorithm, which is dramatically faster than plain Euclid on numbers with thousands of digits.
```c++
BigInt GCD(const BigInt&, const BigInt&)
```
``` c++
GCD(48, 180);    // 12
```
#### LCM
Least common multiple, always non-negative. `LCM(0, x)` is `0`.
```c++
BigInt LCM(const BigInt&, const BigInt&)
```
``` c++
LCM(BigInt(-4), BigInt(6));   // 12
```
#### ISqrt
Integer square root: the largest integer `r` such that `r * r <= x`. Newton's method with precision doubling (the root of the top half of the number seeds the full-size iteration). Throws `std::domain_error` for a negative argument.
```c++
BigInt ISqrt(const BigInt&)
```
``` c++
ISqrt(1000);                        // 31
ISqrt(2_bi * (10_bi ^ 30));         // 1414213562373095
```
#### Fibonacci
Uses the fast doubling method. `Fibonacci(0)` is `0`, `Fibonacci(1)` is `1`. Throws `std::domain_error` for a negative argument.
```c++
BigInt Fibonacci(const int)
```
``` c++
Fibonacci(100);  // 354224848179261915075
```
#### Binomial
Binomial coefficient "n choose k". Returns `0` if `n < 0`, `k < 0` or `k > n`. Small `k` uses the multiplicative formula; otherwise the coefficient is assembled from its prime factorization (sieve plus a product tree), which needs roughly `n / 16` bytes of temporary memory.
```c++
BigInt Binomial(const int, const int)
```
``` c++
Binomial(50, 25);   // 126410606437752
```
#### EvenQ
```c++
bool EvenQ(const BigInt&)
```
#### OddQ
```c++
bool OddQ(const BigInt&)
```
#### IntegerLength
The number of decimal digits (the sign is not counted; the length of `0` is `1`).
```c++
std::size_t IntegerLength(const BigInt&)
```
``` c++
IntegerLength(Factorial(100));   // 158
```
#### Approx
Returns a short scientific-notation approximation with `n` significant digits (default `10`), rounded half up. Trailing zeros are removed. `n` is at least `1`; if `n` is not smaller than `IntegerLength(x)`, all digits are shown.
```c++
std::string Approx(const BigInt&, const std::size_t = 10ull)
```
``` c++
Approx(Factorial(30));         // "2.652528598 x 10 ^ 32"
Approx(Factorial(30), 3);      // "2.65 x 10 ^ 32"
Approx(BigInt(-1200));         // "-1.2 x 10 ^ 3"
Approx(BigInt(12399), 3);      // "1.24 x 10 ^ 4"
Approx(BigInt(99999), 2);      // "1 x 10 ^ 5"
```
### Number theory
#### IsPrime
Miller-Rabin primality test built on `PowMod`. Returns `false` for `n < 2` (negative numbers are not prime). The answer is exact for every `n` below 3.3 * 10^24 (13 fixed prime bases); above that bound 25 prime bases are used, so a composite number can only be reported as prime if it was specially constructed to fool them.
```c++
bool IsPrime(const BigInt&)
```
``` c++
IsPrime(97);                                      // true
IsPrime(3215031751_bi);                           // false (a strong pseudoprime to bases 2, 3, 5 and 7)
IsPrime("170141183460469231731687303715884105727"_bi);   // true, 2^127 - 1
```
#### ExtendedGCD
Returns `g = gcd(|a|, |b|)` together with Bezout coefficients `x` and `y` such that `a * x + b * y == g`. Works for negative arguments and for zero.
```c++
struct ExtendedGCDResult { BigInt g, x, y; };
ExtendedGCDResult ExtendedGCD(const BigInt&, const BigInt&)
```
``` c++
ExtendedGCDResult r = ExtendedGCD(240, 46);
// r.g = 2, r.x = -9, r.y = 47   (240 * -9 + 46 * 47 == 2)
```
#### ModInverse
The modular inverse: the number `x` in `[0, m)` with `a * x == 1 (mod m)`. Throws `std::domain_error` if `m <= 0` or if `gcd(a, m) != 1`, because then no inverse exists.
```c++
BigInt ModInverse(const BigInt& a, const BigInt& m)
```
``` c++
ModInverse(3, 11);                 // 4, because 3 * 4 = 12 = 1 (mod 11)
ModInverse(-3, 11);                // 7
ModInverse(4, 8);                  // throws std::domain_error
```
### Comparison of numbers
#### EqualQ ==
```c++
bool EqualQ(const BigInt&, const BigInt&)
```
#### NotEqualQ !=
```c++
bool NotEqualQ(const BigInt&, const BigInt&)
```
#### GreaterQ >
```c++
bool GreaterQ(const BigInt&, const BigInt&)
```
#### LessQ <
```c++
bool LessQ(const BigInt&, const BigInt&)
```
#### GreaterEqualQ >=
```c++
bool GreaterEqualQ(const BigInt&, const BigInt&)
```
#### LessEqualQ <=
```c++
bool LessEqualQ(const BigInt&, const BigInt&)
```
## BigFrac Functions
Every `BigFrac` is kept in lowest terms with a positive denominator, so `==` is a simple, exact comparison and `1/2`, `2/4` and `-1/-2` are all the same value.
### Basic operations
#### Add +
```c++
BigFrac Add(const BigFrac&, const BigFrac&)
```
#### Subtract -
```c++
BigFrac Subtract(const BigFrac&, const BigFrac&)
```
#### Minus -
```c++
BigFrac Minus(const BigFrac&)
```
#### Multiply *
```c++
BigFrac Multiply(const BigFrac&, const BigFrac&)
```
#### Divide /
Throws `std::runtime_error` if the divisor is zero.
```c++
BigFrac Divide(const BigFrac&, const BigFrac&)
```
#### Pow ^
Negative exponents are supported (`Pow(BigFrac(2, 3), -3)` is `27 / 8`). Throws `std::runtime_error` for zero raised to a negative power and `std::domain_error` for `0^0`.
```c++
BigFrac Pow(const BigFrac&, const int)
```
### Advanced operations
#### Abs
```c++
BigFrac Abs(const BigFrac&)
```
#### Harmonic
The n-th harmonic number 1 + 1/2 + ... + 1/n, computed by binary splitting. `Harmonic(0)` is `0`. Throws `std::domain_error` for a negative argument.
```c++
BigFrac Harmonic(const int)
```
``` c++
Harmonic(10);   // 7381 / 2520
```
#### Floor
The greatest integer not larger than the fraction.
```c++
BigInt Floor(const BigFrac&)
```
#### Ceiling
The least integer not smaller than the fraction.
```c++
BigInt Ceiling(const BigFrac&)
```
#### Truncate
Rounds toward zero.
```c++
BigInt Truncate(const BigFrac&)
```
#### Round
The nearest integer; exact halves go to the even neighbor (like Mathematica's `Round`).
```c++
BigInt Round(const BigFrac&)
```
``` c++
Floor(BigFrac(-7, 2));      // -4
Ceiling(BigFrac(-7, 2));    // -3
Truncate(BigFrac(-7, 2));   // -3
Round(BigFrac(5, 2));       // 2
Round(BigFrac(7, 2));       // 4
Round(BigFrac(-5, 2));      // -2
Round(BigFrac(10, 3));      // 3
```
#### Approx
Returns the value in scientific notation with `digits` significant digits (default `16`), correctly rounded half up. The digits are computed with exact integer arithmetic, so the result is right for fractions of any size and does not depend on the locale.
```c++
std::string Approx(const BigFrac&, const std::size_t digits = 16)
```
``` c++
Approx(BigFrac(2, 3));       // "6.666666666666667 x 10 ^ -1"
Approx(BigFrac(1, 3), 5);    // "3.3333 x 10 ^ -1"
Approx(BigFrac(-22, 7));     // "-3.142857142857143 x 10 ^ 0"
Approx(BigFrac());           // "0"
```
### Comparison of fractions
#### EqualQ ==
```c++
bool EqualQ(const BigFrac&, const BigFrac&)
```
#### NotEqualQ !=
```c++
bool NotEqualQ(const BigFrac&, const BigFrac&)
```
#### GreaterQ >
```c++
bool GreaterQ(const BigFrac&, const BigFrac&)
```
#### LessQ <
```c++
bool LessQ(const BigFrac&, const BigFrac&)
```
#### GreaterEqualQ >=
```c++
bool GreaterEqualQ(const BigFrac&, const BigFrac&)
```
#### LessEqualQ <=
```c++
bool LessEqualQ(const BigFrac&, const BigFrac&)
```

## Error Handling
All errors are reported with standard exceptions, so a single `catch (const std::exception&)` handles everything.

| Situation | Exception |
|---|---|
| A string is not a valid integer | `std::invalid_argument` |
| Converting a `BigInt` to a built-in integer type that is too small for it | `std::overflow_error` |
| Division or remainder by zero (also `BigFrac / 0`), a fraction with a zero denominator, zero to a negative power (`BigFrac`) | `std::runtime_error` |
| `0^0`, a negative exponent (`BigInt`), `Factorial`, `Fibonacci`, `ISqrt`, `Harmonic` of a negative number, invalid `PowMod` arguments, `ModInverse` with a modulus `<= 0` or a value that has no inverse | `std::domain_error` |

``` c++
#include <iostream>
#include <stdexcept>
#include "bigint.h"

int main()
{
    try
    {
        BigInt a("12x");
    }
    catch (const std::invalid_argument& e)
    {
        std::cout << e.what() << '\n';   // ERROR: Not a number
    }

    try
    {
        BigInt b = BigInt(1) / BigInt(0);
    }
    catch (const std::runtime_error& e)
    {
        std::cout << e.what() << '\n';   // Division by zero
    }
}
```

## Performance
`BigInt` stores a number as a vector of 32-bit limbs in base 10^9 (9 decimal digits per limb), little-endian. This makes addition and subtraction linear, multiplication use 81 digit-products per machine multiplication, and printing a number in decimal trivial.

| Operation | Algorithm |
|---|---|
| `+`, `-`, comparisons | O(n) |
| `*` | schoolbook, Karatsuba from about 40 limbs (360 digits) |
| `/`, `%`, `DivMod` | Knuth algorithm D, O(n * m) |
| `Pow`, `PowMod` | square-and-multiply |
| `Factorial` | balanced product tree |
| `Fibonacci` | fast doubling |
| `Binomial` | multiplicative formula for small `k`, otherwise prime factorization (sieve and product tree) |
| `ISqrt` | Newton's method with precision doubling |
| `Harmonic` | binary splitting, a single reduction at the end |
| `GCD`, `LCM`, `BigFrac` reduction | Lehmer's algorithm (many Euclid steps per pass over the digits) |
| `ExtendedGCD`, `ModInverse` | Euclid's algorithm with cofactors |
| `IsPrime` | trial division by small primes, then Miller-Rabin on top of `PowMod` |
| `Approx` | exact integer scaling and one division; only the leading digits are formatted |

Division is quadratic and multiplication is Karatsuba, so operations on numbers with many hundreds of thousands of digits can take seconds.

Larger divisions dominate the cost of `ISqrt`, so very large square roots remain the slowest operation. Objects share no global state, so independent objects can be used from different threads.

## License
Released under the MIT License. See the header of `bigint.h` for the full text.
