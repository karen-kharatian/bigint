/*
    bigint

    Copyright (c) 2026 Karen Kharatian

    https://github.com/karen-kharatian
    https://k-soft.itch.io
    https://sourceforge.net/u/k-soft

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.
*/

#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

class BigInt
{
private:
    // Magnitude in base 10^9, little-endian (mag[0] is the least significant limb).
    // Invariants: no high zero limbs; zero is an empty vector and is never negative.
    std::vector<std::uint32_t> mag;
    bool sign = false;

    void parse(const char*, std::size_t);
    void set_u64(unsigned long long, bool);
    void add_signed(const BigInt&, bool);
    static int compare(const BigInt&, const BigInt&);
    bool magnitude_u64(unsigned long long&) const;   // false if |value| does not fit
    [[noreturn]] static void throw_overflow();
public:
    BigInt() = default;
    explicit BigInt(const std::string&);
    explicit BigInt(const char*);

    // Implicit conversion from any integer type (BigInt x = 0; x += 5; ...).
    template <class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int> = 0>
    BigInt(T v)
    {
        if constexpr (std::is_signed_v<T>)
            set_u64(v < 0 ? 0ull - static_cast<unsigned long long>(v) : static_cast<unsigned long long>(v), v < 0);
        else
            set_u64(static_cast<unsigned long long>(v), false);
    }

    // Assignment from string literals / std::string. These are templates on purpose:
    // a plain operator=(const char*) would hijack "x = 0" (0 is a null pointer constant).
    template <std::size_t N>
    BigInt& operator=(const char(&s)[N]) { return *this = BigInt(static_cast<const char*>(s)); }
    template <class S, std::enable_if_t<std::is_same_v<S, std::string>, int> = 0>
    BigInt& operator=(const S& s) { return *this = BigInt(s); }

    BigInt& operator+=(const BigInt&);
    BigInt& operator-=(const BigInt&);
    BigInt& operator*=(const BigInt&);
    BigInt& operator/=(const BigInt&);
    BigInt& operator%=(const BigInt&);
    BigInt& operator^=(int);
    BigInt& operator++();
    BigInt& operator--();
    BigInt operator++(int);
    BigInt operator--(int);

    bool is_zero() const { return mag.empty(); }
    std::string get_value() const;   // decimal digits of the magnitude (no sign)
    std::string to_string() const;   // decimal digits with a leading '-' if negative
    bool get_sign() const;

    // Explicit conversions. Integer conversions throw std::overflow_error when the value
    // does not fit (use fits<T>() to check first). to_double() is approximate (a few ulps)
    // and returns +-infinity when the magnitude is too large for a double.
    template <class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int> = 0>
    bool fits() const
    {
        unsigned long long m = 0;
        if (!magnitude_u64(m)) return false;
        if (sign)
        {
            if constexpr (std::is_signed_v<T>)
                return m - 1 <= static_cast<unsigned long long>(std::numeric_limits<T>::max());
            else
                return false;
        }
        return m <= static_cast<unsigned long long>(std::numeric_limits<T>::max());
    }

    template <class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int> = 0>
    explicit operator T() const
    {
        if (!fits<T>()) throw_overflow();
        unsigned long long m = 0;
        magnitude_u64(m);
        if constexpr (std::is_signed_v<T>)
        {
            if (sign) return static_cast<T>(-static_cast<T>(m - 1) - 1);   // exact even for the minimum value
        }
        return static_cast<T>(m);
    }

    double to_double() const;
    explicit operator double() const { return to_double(); }

    friend std::ostream& operator<<(std::ostream&, const BigInt&);
    friend std::istream& operator>>(std::istream&, BigInt&);

    friend BigInt operator+(BigInt, const BigInt&);
    friend BigInt operator-(BigInt, const BigInt&);
    friend BigInt operator-(const BigInt&);
    friend BigInt operator+(const BigInt&);
    friend BigInt operator*(const BigInt&, const BigInt&);
    friend BigInt operator/(const BigInt&, const BigInt&);   // truncates toward zero
    friend BigInt operator%(const BigInt&, const BigInt&);   // sign follows the dividend
    friend BigInt operator^(const BigInt&, int);

    friend bool operator>=(const BigInt&, const BigInt&);
    friend bool operator<=(const BigInt&, const BigInt&);
    friend bool operator==(const BigInt&, const BigInt&);
    friend bool operator!=(const BigInt&, const BigInt&);
    friend bool operator>(const BigInt&, const BigInt&);
    friend bool operator<(const BigInt&, const BigInt&);

    friend BigInt Abs(const BigInt&);
    friend BigInt Factorial(int);
    friend BigInt GCD(const BigInt&, const BigInt&);
    friend BigInt LCM(const BigInt&, const BigInt&);
    friend BigInt ISqrt(const BigInt&);
    friend BigInt Fibonacci(int);
    friend BigInt Binomial(int, int);
    friend bool EvenQ(const BigInt&);
    friend bool OddQ(const BigInt&);
    friend std::size_t IntegerLength(const BigInt&);
    friend std::string Approx(const BigInt&, std::size_t);
    friend std::pair<BigInt, BigInt> DivMod(const BigInt&, const BigInt&);
    friend BigInt Mod(const BigInt&, const BigInt&);
    friend BigInt PowMod(const BigInt&, const BigInt&, const BigInt&);
};

inline BigInt Add(const BigInt& x, const BigInt& y) { return x + y; }
inline BigInt Subtract(const BigInt& x, const BigInt& y) { return x - y; }
inline BigInt Minus(const BigInt& x) { return -x; }
inline BigInt Multiply(const BigInt& x, const BigInt& y) { return x * y; }
inline BigInt Divide(const BigInt& x, const BigInt& y) { return x / y; }
inline BigInt Remainder(const BigInt& x, const BigInt& y) { return x % y; }
inline BigInt Pow(const BigInt& x, const int y) { return x ^ y; }

inline bool EqualQ(const BigInt& x, const BigInt& y) { return x == y; }
inline bool NotEqualQ(const BigInt& x, const BigInt& y) { return x != y; }
inline bool GreaterQ(const BigInt& x, const BigInt& y) { return x > y; }
inline bool LessQ(const BigInt& x, const BigInt& y) { return x < y; }
inline bool GreaterEqualQ(const BigInt& x, const BigInt& y) { return x >= y; }
inline bool LessEqualQ(const BigInt& x, const BigInt& y) { return x <= y; }

BigInt Abs(const BigInt&);
BigInt Factorial(int);
BigInt GCD(const BigInt&, const BigInt&);
BigInt LCM(const BigInt&, const BigInt&);
BigInt ISqrt(const BigInt&);
BigInt Fibonacci(int);
BigInt Binomial(int, int);
bool EvenQ(const BigInt&);
bool OddQ(const BigInt&);
std::size_t IntegerLength(const BigInt&);
std::string Approx(const BigInt&, std::size_t = 10);

// Quotient (truncated) and remainder in one pass.
std::pair<BigInt, BigInt> DivMod(const BigInt&, const BigInt&);
// Floored modulus: the result has the sign of the modulus (like Mathematica's Mod).
BigInt Mod(const BigInt&, const BigInt&);
// (base ^ exp) mod m, with exp >= 0 and m > 0.
BigInt PowMod(const BigInt&, const BigInt&, const BigInt&);

// Miller-Rabin primality test built on PowMod. Returns false for n < 2.
// Deterministic for n < 3.3 * 10^24 (first 13 prime bases); above that it uses the first
// 25 prime bases: a composite number can only pass if it was specially constructed to fool them.
bool IsPrime(const BigInt&);

// g = gcd(|a|, |b|) >= 0 together with Bezout coefficients: a*x + b*y == g.
struct ExtendedGCDResult
{
    BigInt g, x, y;
};
ExtendedGCDResult ExtendedGCD(const BigInt&, const BigInt&);

// The x in [0, m) with a*x == 1 (mod m), m > 0. Throws std::domain_error if gcd(a, m) != 1.
BigInt ModInverse(const BigInt&, const BigInt&);

// User-defined literals: 123456789012345678901234567890_bi  and  "-123"_bi
BigInt operator""_bi(const char*);
BigInt operator""_bi(const char*, std::size_t);

namespace bigint_detail
{
    // Types that may be mixed with BigFrac in arithmetic and comparisons.
    template <class T>
    inline constexpr bool is_mixed_v = (std::is_integral_v<T> && !std::is_same_v<T, bool>) || std::is_same_v<T, BigInt>;
}

class BigFrac
{
private:
    // Invariants: denom > 0, gcd(|num|, denom) == 1, zero is 0/1.
    BigInt num;
    BigInt denom{ 1 };

    struct Raw {};
    BigFrac(Raw, BigInt n, BigInt d) : num(std::move(n)), denom(std::move(d)) {}
    void normalize();
public:
    BigFrac() = default;
    explicit BigFrac(const BigInt&);
    BigFrac(const BigInt&, const BigInt&);

    const BigInt& get_numerator() const;
    const BigInt& get_denominator() const;

    bool is_integer() const;
    std::string to_string() const;   // "n" for integers, otherwise "n / d"
    double to_double() const;        // approximate (a few ulps), may overflow to +-infinity
    explicit operator double() const { return to_double(); }

    friend std::ostream& operator<<(std::ostream&, const BigFrac&);

    BigFrac& operator+=(const BigFrac&);
    BigFrac& operator-=(const BigFrac&);
    BigFrac& operator*=(const BigFrac&);
    BigFrac& operator/=(const BigFrac&);
    BigFrac& operator^=(int);

    // Mixed forms: x += 1, x *= BigInt(3), ...
    template <class T, std::enable_if_t<bigint_detail::is_mixed_v<T>, int> = 0>
    BigFrac& operator+=(const T& y) { return *this += BigFrac(BigInt(y)); }
    template <class T, std::enable_if_t<bigint_detail::is_mixed_v<T>, int> = 0>
    BigFrac& operator-=(const T& y) { return *this -= BigFrac(BigInt(y)); }
    template <class T, std::enable_if_t<bigint_detail::is_mixed_v<T>, int> = 0>
    BigFrac& operator*=(const T& y) { return *this *= BigFrac(BigInt(y)); }
    template <class T, std::enable_if_t<bigint_detail::is_mixed_v<T>, int> = 0>
    BigFrac& operator/=(const T& y) { return *this /= BigFrac(BigInt(y)); }

    friend BigFrac operator+(const BigFrac&, const BigFrac&);
    friend BigFrac operator-(const BigFrac&, const BigFrac&);
    friend BigFrac operator-(const BigFrac&);
    friend BigFrac operator*(const BigFrac&, const BigFrac&);
    friend BigFrac operator/(const BigFrac&, const BigFrac&);
    friend BigFrac operator^(const BigFrac&, int);

    friend bool operator>=(const BigFrac&, const BigFrac&);
    friend bool operator<=(const BigFrac&, const BigFrac&);
    friend bool operator==(const BigFrac&, const BigFrac&);
    friend bool operator!=(const BigFrac&, const BigFrac&);
    friend bool operator>(const BigFrac&, const BigFrac&);
    friend bool operator<(const BigFrac&, const BigFrac&);

    friend BigFrac Abs(const BigFrac&);
    friend BigFrac Harmonic(int);
};

inline BigFrac Add(const BigFrac& x, const BigFrac& y) { return x + y; }
inline BigFrac Subtract(const BigFrac& x, const BigFrac& y) { return x - y; }
inline BigFrac Minus(const BigFrac& x) { return -x; }
inline BigFrac Multiply(const BigFrac& x, const BigFrac& y) { return x * y; }
inline BigFrac Divide(const BigFrac& x, const BigFrac& y) { return x / y; }
inline BigFrac Pow(const BigFrac& x, const int y) { return x ^ y; }

inline bool EqualQ(const BigFrac& x, const BigFrac& y) { return x == y; }
inline bool NotEqualQ(const BigFrac& x, const BigFrac& y) { return x != y; }
inline bool GreaterQ(const BigFrac& x, const BigFrac& y) { return x > y; }
inline bool LessQ(const BigFrac& x, const BigFrac& y) { return x < y; }
inline bool GreaterEqualQ(const BigFrac& x, const BigFrac& y) { return x >= y; }
inline bool LessEqualQ(const BigFrac& x, const BigFrac& y) { return x <= y; }

// Mixed BigFrac / integer (or BigInt) operators: x + 1, 2 * x, x < BigInt(5), ...
// Only built-in integers and BigInt take part, so the BigFrac/BigFrac operators stay unambiguous.
#define BIGFRAC_MIXED_OP(op, result) \
    template <class T, std::enable_if_t<bigint_detail::is_mixed_v<T>, int> = 0> \
    inline result operator op(const BigFrac& x, const T& y) { return x op BigFrac(BigInt(y)); } \
    template <class T, std::enable_if_t<bigint_detail::is_mixed_v<T>, int> = 0> \
    inline result operator op(const T& x, const BigFrac& y) { return BigFrac(BigInt(x)) op y; }

BIGFRAC_MIXED_OP(+, BigFrac)
BIGFRAC_MIXED_OP(-, BigFrac)
BIGFRAC_MIXED_OP(*, BigFrac)
BIGFRAC_MIXED_OP(/, BigFrac)
BIGFRAC_MIXED_OP(==, bool)
BIGFRAC_MIXED_OP(!=, bool)
BIGFRAC_MIXED_OP(<, bool)
BIGFRAC_MIXED_OP(>, bool)
BIGFRAC_MIXED_OP(<=, bool)
BIGFRAC_MIXED_OP(>=, bool)

#undef BIGFRAC_MIXED_OP

BigFrac Abs(const BigFrac&);
BigFrac Harmonic(int);

// Integer rounding of a fraction.
BigInt Floor(const BigFrac&);      // greatest integer <= x
BigInt Ceiling(const BigFrac&);    // least integer >= x
BigInt Truncate(const BigFrac&);   // rounds toward zero
BigInt Round(const BigFrac&);      // nearest integer, ties go to the even one (like Mathematica)

// Scientific notation with `digits` significant digits, correctly rounded (half up).
std::string Approx(const BigFrac&, std::size_t digits = 16);
