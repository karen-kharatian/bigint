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

// User-defined literals: 123456789012345678901234567890_bi  and  "-123"_bi
BigInt operator""_bi(const char*);
BigInt operator""_bi(const char*, std::size_t);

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

    friend std::ostream& operator<<(std::ostream&, const BigFrac&);

    BigFrac& operator+=(const BigFrac&);
    BigFrac& operator-=(const BigFrac&);
    BigFrac& operator*=(const BigFrac&);
    BigFrac& operator/=(const BigFrac&);
    BigFrac& operator^=(int);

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
    friend std::string Approx(const BigFrac&);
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

BigFrac Abs(const BigFrac&);
BigFrac Harmonic(int);

std::string Approx(const BigFrac&);
std::string Approx(const BigFrac&);
