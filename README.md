# bigint

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![Static Badge](https://img.shields.io/badge/C%2B%2B-17-blue?)](https://isocpp.org/)


## Simple C++ Library for Large Integers and Fractions

**bigint** is a lightweight C++ library for working with arbitrarily large integers and exact fractions. It is designed with simplicity in mind: one header, one implementation file, no dependencies.

## Features
- Arbitrarily large integers (`BigInt`), limited only by available memory
- Exact rational numbers (`BigFrac`), always kept in lowest terms
- Fast: numbers are stored in base 10^9 limbs, with Karatsuba multiplication and Knuth long division
- Natural syntax: all the usual operators, plus Mathematica-style named functions (`Factorial`, `GCD`, `Fibonacci`, ...)
- Implicit conversion from built-in integer types (`BigInt x = 42;`)
- Clear error handling with standard exceptions
- Minimalistic and easy to integrate, no external dependencies, no global state
- 48 functions

## Usage
Copy `bigint.h` and `bigint.cpp` into your project, include the header and compile both files with a C++17 (or newer) compiler:

``` bash
g++ -std=c++17 -O2 main.cpp bigint.cpp -o main
```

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

    std::istringstream in("-00042 foo");
    BigInt x;
    in >> x;                                  // reads one whitespace-separated token
    std::cout << x << std::endl;              // -42
}
```
If the token read by `operator>>` is not a valid integer, the stream's `failbit` is set and the value is left unchanged.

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

    std::cout << value << ' ' << text << ' ' << sign << ' ' << zero << ' ' << num << ' ' << den << '\n';
}
```
Note that `get_value()` and `to_string()` build a new string on every call (the number itself is not stored as text), so store the result if you need it more than once.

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

Because `BigInt` converts implicitly from integers, mixed expressions such as `x + 1`, `2 * x` or `x == 0` work as expected.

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
Greatest common divisor, always non-negative. `GCD(0, 0)` is `0`.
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
Integer square root: the largest integer `r` such that `r * r <= x`. Throws `std::domain_error` for a negative argument.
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
Binomial coefficient "n choose k". Returns `0` if `n < 0`, `k < 0` or `k > n`.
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
Returns a short scientific-notation approximation using the first `n` significant digits (default `10`). The digits are truncated, not rounded, and trailing zeros are removed. `n` is clamped to the range `[1, IntegerLength(x)]`.
```c++
std::string Approx(const BigInt&, const std::size_t = 10ull)
```
``` c++
Approx(Factorial(30));         // "2.652528598 x 10 ^ 32"
Approx(Factorial(30), 3);      // "2.65 x 10 ^ 32"
Approx(BigInt(-1200));         // "-1.2 x 10 ^ 3"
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
#### Approx
Returns the value in scientific notation with about 16 significant digits (the result is truncated to double precision of the leading digits, so it works for fractions of any size).
```c++
std::string Approx(const BigFrac&)
```
``` c++
Approx(BigFrac(1, 3));      // "3.333333333333333 x 10 ^ -1"
Approx(BigFrac(-22, 7));    // "-3.142857142857143 x 10 ^ 0"
Approx(BigFrac());          // "0"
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
| Division or remainder by zero, a fraction with a zero denominator, zero to a negative power (`BigFrac`) | `std::runtime_error` |
| `0^0`, a negative exponent (`BigInt`), `Factorial`, `Fibonacci`, `ISqrt`, `Harmonic` of a negative number, invalid `PowMod` arguments | `std::domain_error` |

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
| `Binomial` | multiplicative formula with exact small divisions |
| `ISqrt` | Newton's method with a close starting guess |
| `Harmonic` | binary splitting, a single reduction at the end |
| `GCD` | Euclid's algorithm on top of fast division |

Multiplication and division are quadratic (with Karatsuba for large operands), so operations on numbers with many hundreds of thousands of digits can take seconds. Objects share no global state, so independent objects can be used from different threads.

## License
Released under the MIT License. See the header of `bigint.h` for the full text.
