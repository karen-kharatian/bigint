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

#include "bigint.h"

#include <algorithm>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace
{
    using Mag = std::vector<std::uint32_t>;

    constexpr std::uint32_t BASE = 1000000000u;
    constexpr std::size_t KARATSUBA_THRESHOLD = 40;   // in limbs

    void trim(Mag& a)
    {
        while (!a.empty() && a.back() == 0) a.pop_back();
    }

    Mag fromU64(std::uint64_t v)
    {
        Mag m;
        while (v) { m.push_back(static_cast<std::uint32_t>(v % BASE)); v /= BASE; }
        return m;
    }

    int cmpMag(const Mag& a, const Mag& b)
    {
        if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
        for (std::size_t i = a.size(); i-- > 0;)
            if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        return 0;
    }

    // r += x * BASE^shift
    void addInto(Mag& r, const Mag& x, std::size_t shift)
    {
        if (x.empty()) return;
        if (r.size() < x.size() + shift) r.resize(x.size() + shift, 0);
        std::uint32_t carry = 0;
        std::size_t k = shift;
        for (std::size_t i = 0; i < x.size(); ++i, ++k)
        {
            std::uint32_t s = r[k] + x[i] + carry;   // < 2*BASE, fits in 32 bits
            if (s >= BASE) { s -= BASE; carry = 1; }
            else carry = 0;
            r[k] = s;
        }
        while (carry)
        {
            if (k == r.size()) r.push_back(0);
            if (++r[k] == BASE) r[k] = 0; else carry = 0;
            ++k;
        }
    }

    // a -= b, requires a >= b
    void subInPlace(Mag& a, const Mag& b)
    {
        std::int64_t borrow = 0;
        std::size_t i = 0;
        for (; i < b.size(); ++i)
        {
            std::int64_t d = static_cast<std::int64_t>(a[i]) - b[i] - borrow;
            if (d < 0) { d += BASE; borrow = 1; }
            else borrow = 0;
            a[i] = static_cast<std::uint32_t>(d);
        }
        for (; borrow; ++i)
        {
            if (a[i] == 0) a[i] = BASE - 1;
            else { --a[i]; borrow = 0; }
        }
        trim(a);
    }

    void mulSmallInPlace(Mag& a, std::uint32_t m)
    {
        if (m == 0 || a.empty()) { a.clear(); return; }
        std::uint64_t carry = 0;
        for (auto& limb : a)
        {
            const std::uint64_t cur = static_cast<std::uint64_t>(limb) * m + carry;
            limb = static_cast<std::uint32_t>(cur % BASE);
            carry = cur / BASE;
        }
        while (carry) { a.push_back(static_cast<std::uint32_t>(carry % BASE)); carry /= BASE; }
    }

    // a /= d, returns the remainder. d != 0.
    std::uint32_t divSmallInPlace(Mag& a, std::uint32_t d)
    {
        std::uint64_t rem = 0;
        for (std::size_t i = a.size(); i-- > 0;)
        {
            const std::uint64_t cur = rem * BASE + a[i];
            a[i] = static_cast<std::uint32_t>(cur / d);
            rem = cur % d;
        }
        trim(a);
        return static_cast<std::uint32_t>(rem);
    }

    Mag mulSchool(const Mag& a, const Mag& b)
    {
        Mag r(a.size() + b.size(), 0);
        for (std::size_t i = 0; i < a.size(); ++i)
        {
            if (a[i] == 0) continue;
            const std::uint64_t ai = a[i];
            std::uint64_t carry = 0;
            for (std::size_t j = 0; j < b.size(); ++j)
            {
                const std::uint64_t cur = r[i + j] + ai * b[j] + carry;
                r[i + j] = static_cast<std::uint32_t>(cur % BASE);
                carry = cur / BASE;
            }
            r[i + b.size()] = static_cast<std::uint32_t>(carry);
        }
        trim(r);
        return r;
    }

    Mag mulMag(const Mag& a, const Mag& b)
    {
        if (a.empty() || b.empty()) return {};
        if (std::min(a.size(), b.size()) < KARATSUBA_THRESHOLD) return mulSchool(a, b);

        // Karatsuba: x = x1*BASE^h + x0
        const std::size_t h = std::max(a.size(), b.size()) / 2;
        auto lowPart = [h](const Mag& x) { Mag r(x.begin(), x.begin() + std::min(h, x.size())); trim(r); return r; };
        auto highPart = [h](const Mag& x) { return x.size() > h ? Mag(x.begin() + h, x.end()) : Mag(); };

        const Mag a0 = lowPart(a), a1 = highPart(a);
        const Mag b0 = lowPart(b), b1 = highPart(b);

        Mag z0 = mulMag(a0, b0);
        Mag z2 = mulMag(a1, b1);
        Mag sa = a0; addInto(sa, a1, 0);
        Mag sb = b0; addInto(sb, b1, 0);
        Mag z1 = mulMag(sa, sb);
        subInPlace(z1, z0);
        subInPlace(z1, z2);

        Mag r = std::move(z0);
        addInto(r, z1, h);
        addInto(r, z2, 2 * h);
        trim(r);
        return r;
    }

    // Knuth algorithm D. b must be non-zero. Fills q and r completely.
    void divModMag(const Mag& a, const Mag& b, Mag& q, Mag& r)
    {
        if (cmpMag(a, b) < 0) { q.clear(); r = a; return; }
        if (b.size() == 1)
        {
            q = a;
            const std::uint32_t rem = divSmallInPlace(q, b[0]);
            r.clear();
            if (rem) r.push_back(rem);
            return;
        }

        const std::size_t n = b.size();
        const std::size_t m = a.size() - n;

        // Normalize so that the top limb of the divisor is >= BASE/2.
        const std::uint32_t d = BASE / (b.back() + 1);
        Mag u = a;
        mulSmallInPlace(u, d);
        u.resize(a.size() + 1, 0);
        Mag v = b;
        mulSmallInPlace(v, d);

        const std::uint64_t vTop = v[n - 1], vSecond = v[n - 2];
        q.assign(m + 1, 0);

        for (std::size_t j = m + 1; j-- > 0;)
        {
            const std::uint64_t num = static_cast<std::uint64_t>(u[j + n]) * BASE + u[j + n - 1];
            std::uint64_t qhat = num / vTop;
            std::uint64_t rhat = num % vTop;
            while (qhat >= BASE || qhat * vSecond > rhat * BASE + u[j + n - 2])
            {
                --qhat;
                rhat += vTop;
                if (rhat >= BASE) break;
            }

            // u[j .. j+n] -= qhat * v
            std::int64_t borrow = 0;
            std::uint64_t carry = 0;
            for (std::size_t i = 0; i < n; ++i)
            {
                const std::uint64_t p = qhat * v[i] + carry;
                carry = p / BASE;
                std::int64_t t = static_cast<std::int64_t>(u[i + j]) - borrow - static_cast<std::int64_t>(p % BASE);
                if (t < 0) { t += BASE; borrow = 1; }
                else borrow = 0;
                u[i + j] = static_cast<std::uint32_t>(t);
            }
            std::int64_t t = static_cast<std::int64_t>(u[j + n]) - borrow - static_cast<std::int64_t>(carry);
            if (t < 0)
            {
                // qhat was one too large: add the divisor back.
                u[j + n] = static_cast<std::uint32_t>(t + BASE);
                --qhat;
                std::uint32_t c = 0;
                for (std::size_t i = 0; i < n; ++i)
                {
                    std::uint32_t s = u[i + j] + v[i] + c;
                    if (s >= BASE) { s -= BASE; c = 1; }
                    else c = 0;
                    u[i + j] = s;
                }
                u[j + n] = (u[j + n] + c) % BASE;
            }
            else u[j + n] = static_cast<std::uint32_t>(t);

            q[j] = static_cast<std::uint32_t>(qhat);
        }

        trim(q);
        u.resize(n);
        trim(u);
        divSmallInPlace(u, d);   // undo normalization
        r = std::move(u);
    }

    // base^e for e >= 1 (square-and-multiply)
    BigInt powBig(const BigInt& base, unsigned e)
    {
        BigInt b(base), result(1);
        while (true)
        {
            if (e & 1u) result *= b;
            e >>= 1;
            if (e == 0) break;
            b *= b;
        }
        return result;
    }

    // Product of all integers in [lo, hi], lo >= 1, hi < 2^32 (balanced product tree).
    Mag prodRange(std::uint64_t lo, std::uint64_t hi)
    {
        if (hi - lo < 8)
        {
            Mag m = fromU64(lo);
            for (std::uint64_t i = lo + 1; i <= hi; ++i) mulSmallInPlace(m, static_cast<std::uint32_t>(i));
            return m;
        }
        const std::uint64_t mid = lo + (hi - lo) / 2;
        return mulMag(prodRange(lo, mid), prodRange(mid + 1, hi));
    }

    // Sum of 1/k for k in [a, b] as an unreduced fraction p/q.
    void harmonicRange(long long a, long long b, BigInt& p, BigInt& q)
    {
        if (a == b) { p = BigInt(1); q = BigInt(a); return; }
        const long long mid = a + (b - a) / 2;
        BigInt p1, q1, p2, q2;
        harmonicRange(a, mid, p1, q1);
        harmonicRange(mid + 1, b, p2, q2);
        p = p1 * q2 + p2 * q1;
        q = q1 * q2;
    }
} // namespace

// ---------------------------------------------------------------- BigInt ----

void BigInt::parse(const char* s, std::size_t n)
{
    std::size_t i = 0;
    bool negative = false;
    if (n > 0 && (s[0] == '-' || s[0] == '+')) { negative = (s[0] == '-'); i = 1; }
    if (i == n) throw std::invalid_argument("ERROR: Not a number");
    for (std::size_t k = i; k < n; ++k)
        if (s[k] < '0' || s[k] > '9') throw std::invalid_argument("ERROR: Not a number");
    while (i < n&& s[i] == '0') ++i;   // skip leading zeros

    Mag m;
    m.reserve((n - i + 8) / 9);
    for (std::size_t end = n; end > i;)
    {
        const std::size_t start = (end - i > 9) ? end - 9 : i;
        std::uint32_t v = 0;
        for (std::size_t k = start; k < end; ++k) v = v * 10 + static_cast<std::uint32_t>(s[k] - '0');
        m.push_back(v);
        end = start;
    }
    // Commit only after everything succeeded (strong exception guarantee).
    mag = std::move(m);
    sign = negative && !mag.empty();
}

void BigInt::set_u64(unsigned long long v, bool negative)
{
    mag = fromU64(v);
    sign = negative && !mag.empty();
}

BigInt::BigInt(const std::string& s) { parse(s.data(), s.size()); }

BigInt::BigInt(const char* s)
{
    if (s == nullptr) throw std::invalid_argument("ERROR: Not a number");
    parse(s, std::char_traits<char>::length(s));
}

BigInt operator""_bi(const char* s) { return BigInt(s); }
BigInt operator""_bi(const char* s, std::size_t n) { return BigInt(std::string(s, n)); }

int BigInt::compare(const BigInt& x, const BigInt& y)
{
    if (x.sign != y.sign) return x.sign ? -1 : 1;   // zero is never negative
    const int c = cmpMag(x.mag, y.mag);
    return x.sign ? -c : c;
}

void BigInt::add_signed(const BigInt& o, bool o_neg)
{
    if (o.mag.empty()) return;
    if (this == &o) { const BigInt tmp(o); add_signed(tmp, o_neg); return; }
    if (mag.empty()) { mag = o.mag; sign = o_neg; return; }
    if (sign == o_neg) { addInto(mag, o.mag, 0); return; }

    const int c = cmpMag(mag, o.mag);
    if (c == 0) { mag.clear(); sign = false; }
    else if (c > 0) subInPlace(mag, o.mag);
    else
    {
        Mag r = o.mag;
        subInPlace(r, mag);
        mag = std::move(r);
        sign = o_neg;
    }
}

std::string BigInt::get_value() const
{
    if (mag.empty()) return "0";
    std::string s = std::to_string(mag.back());
    s.reserve(s.size() + 9 * (mag.size() - 1));
    char buf[9];
    for (std::size_t i = mag.size() - 1; i-- > 0;)
    {
        std::uint32_t v = mag[i];
        for (int k = 8; k >= 0; --k) { buf[k] = static_cast<char>('0' + v % 10); v /= 10; }
        s.append(buf, 9);
    }
    return s;
}

std::string BigInt::to_string() const
{
    return sign ? "-" + get_value() : get_value();
}

bool BigInt::get_sign() const { return sign; }

BigInt& BigInt::operator+=(const BigInt& x) { add_signed(x, x.sign); return *this; }
BigInt& BigInt::operator-=(const BigInt& x) { add_signed(x, !x.sign); return *this; }
BigInt& BigInt::operator*=(const BigInt& x) { *this = *this * x; return *this; }
BigInt& BigInt::operator/=(const BigInt& x) { *this = *this / x; return *this; }
BigInt& BigInt::operator%=(const BigInt& x) { *this = *this % x; return *this; }
BigInt& BigInt::operator^=(const int x) { *this = *this ^ x; return *this; }
BigInt& BigInt::operator++() { add_signed(BigInt(1), false); return *this; }
BigInt& BigInt::operator--() { add_signed(BigInt(1), true); return *this; }
BigInt BigInt::operator++(int) { BigInt old(*this); ++*this; return old; }
BigInt BigInt::operator--(int) { BigInt old(*this); --*this; return old; }

std::ostream& operator<<(std::ostream& out, const BigInt& x)
{
    return out << x.to_string();
}

std::istream& operator>>(std::istream& in, BigInt& x)
{
    std::string s;
    if (!(in >> s)) return in;
    try { x = BigInt(s); }
    catch (const std::invalid_argument&) { in.setstate(std::ios::failbit); }
    return in;
}

BigInt operator+(BigInt x, const BigInt& y) { x += y; return x; }
BigInt operator-(BigInt x, const BigInt& y) { x -= y; return x; }

BigInt operator-(const BigInt& x)
{
    BigInt r(x);
    if (!r.mag.empty()) r.sign = !r.sign;   // never produce "-0"
    return r;
}

BigInt operator+(const BigInt& x) { return x; }

BigInt operator*(const BigInt& x, const BigInt& y)
{
    BigInt z;
    z.mag = mulMag(x.mag, y.mag);
    z.sign = !z.mag.empty() && (x.sign != y.sign);
    return z;
}

std::pair<BigInt, BigInt> DivMod(const BigInt& x, const BigInt& y)
{
    if (y.mag.empty()) throw std::runtime_error("Division by zero");
    BigInt q, r;
    divModMag(x.mag, y.mag, q.mag, r.mag);
    q.sign = !q.mag.empty() && (x.sign != y.sign);
    r.sign = !r.mag.empty() && x.sign;
    return { std::move(q), std::move(r) };
}

BigInt operator/(const BigInt& x, const BigInt& y) { return DivMod(x, y).first; }
BigInt operator%(const BigInt& x, const BigInt& y) { return DivMod(x, y).second; }

BigInt Mod(const BigInt& x, const BigInt& m)
{
    BigInt r = x % m;
    if (!r.mag.empty() && r.sign != m.sign) r += m;
    return r;
}

BigInt operator^(const BigInt& x, const int y)
{
    if (y < 0) throw std::domain_error("Power is a negative integer");
    if (x.mag.empty())
    {
        if (y == 0) throw std::domain_error("Indeterminate expression 0^0 encountered");
        return BigInt();
    }
    if (y == 0) return BigInt(1);
    return powBig(x, static_cast<unsigned>(y));
}

BigInt PowMod(const BigInt& base, const BigInt& exp, const BigInt& mod)
{
    if (mod.mag.empty() || mod.sign) throw std::domain_error("Modulus must be a positive integer");
    if (exp.sign) throw std::domain_error("Negative exponent");
    BigInt result = Mod(BigInt(1), mod);   // 0 when mod == 1
    BigInt b = Mod(base, mod);
    Mag e = exp.mag;
    while (!e.empty())
    {
        if (e[0] & 1u) result = (result * b) % mod;
        divSmallInPlace(e, 2);
        if (!e.empty()) b = (b * b) % mod;
    }
    return result;
}

bool operator>=(const BigInt& x, const BigInt& y) { return BigInt::compare(x, y) >= 0; }
bool operator<=(const BigInt& x, const BigInt& y) { return BigInt::compare(x, y) <= 0; }
bool operator==(const BigInt& x, const BigInt& y) { return x.sign == y.sign && x.mag == y.mag; }
bool operator!=(const BigInt& x, const BigInt& y) { return !(x == y); }
bool operator>(const BigInt& x, const BigInt& y) { return BigInt::compare(x, y) > 0; }
bool operator<(const BigInt& x, const BigInt& y) { return BigInt::compare(x, y) < 0; }

BigInt Abs(const BigInt& x)
{
    BigInt r(x);
    r.sign = false;
    return r;
}

BigInt Factorial(const int n)
{
    if (n < 0) throw std::domain_error("Factorial of a negative integer");
    BigInt r;
    if (n < 2) r.mag = { 1 };
    else r.mag = prodRange(2, static_cast<std::uint64_t>(n));
    return r;
}

BigInt GCD(const BigInt& x, const BigInt& y)
{
    Mag a = x.mag, b = y.mag, q, r;
    while (!b.empty())
    {
        divModMag(a, b, q, r);
        a = std::move(b);
        b = std::move(r);
    }
    BigInt g;
    g.mag = std::move(a);
    return g;
}

BigInt LCM(const BigInt& x, const BigInt& y)
{
    if (x.mag.empty() || y.mag.empty()) return BigInt();
    BigInt r = Abs(y) * (Abs(x) / GCD(x, y));
    return r;
}

BigInt ISqrt(const BigInt& x)
{
    if (x.sign) throw std::domain_error("Square root of a negative integer");
    if (x.mag.empty()) return BigInt();
    if (x.mag.size() == 1 && x.mag[0] < 2) return BigInt(1);   // sqrt(1) = 1

    // Newton's method from above. The start 10^ceil(digits/2) is >= sqrt(x) and
    // within a factor of ~10 of it, so only O(log digits) iterations are needed.
    const std::size_t k = (IntegerLength(x) + 1) / 2;
    BigInt x0;
    x0.mag.assign(k / 9, 0);
    std::uint32_t top = 1;
    for (std::size_t i = 0; i < k % 9; ++i) top *= 10;
    x0.mag.push_back(top);

    while (true)
    {
        BigInt x1 = x0 + x / x0;
        divSmallInPlace(x1.mag, 2);
        if (x1 >= x0) return x0;
        x0 = std::move(x1);
    }
}

BigInt Fibonacci(const int n)
{
    if (n < 0) throw std::domain_error("Fibonacci of a negative integer");
    if (n == 0) return BigInt();
    int top = 0;
    while ((n >> (top + 1)) != 0) ++top;

    // Fast doubling: F(2k) = F(k)*(2F(k+1) - F(k)), F(2k+1) = F(k)^2 + F(k+1)^2
    BigInt a, b(1);   // F(0), F(1)
    for (int bit = top; bit >= 0; --bit)
    {
        BigInt t = b + b;
        t -= a;
        BigInt c = a * t;
        BigInt d = a * a + b * b;
        if ((n >> bit) & 1) { a = std::move(d); b = c + a; }
        else { a = std::move(c); b = std::move(d); }
    }
    return a;
}

BigInt Binomial(const int n, int k)
{
    if (n < 0 || k < 0 || k > n) return BigInt();
    if (k > n - k) k = n - k;
    BigInt r(1);
    for (int i = 1; i <= k; ++i)
    {
        // C(n-k+i, i) = C(n-k+i-1, i-1) * (n-k+i) / i  (the division is exact)
        mulSmallInPlace(r.mag, static_cast<std::uint32_t>(n - k + i));
        divSmallInPlace(r.mag, static_cast<std::uint32_t>(i));
    }
    return r;
}

bool EvenQ(const BigInt& x) { return x.mag.empty() || x.mag[0] % 2 == 0; }   // BASE is even
bool OddQ(const BigInt& x) { return !EvenQ(x); }

std::size_t IntegerLength(const BigInt& x)
{
    if (x.mag.empty()) return 1;
    std::size_t len = (x.mag.size() - 1) * 9;
    for (std::uint32_t t = x.mag.back(); t; t /= 10) ++len;
    return len;
}

std::string Approx(const BigInt& x, const std::size_t n)
{
    const std::string v = x.get_value();
    std::string d = v.substr(0, std::clamp<std::size_t>(n, 1, v.size()));   // truncates, does not round
    if (d != "0") d.erase(d.find_last_not_of('0') + 1);
    if (d.length() > 1) d.insert(1, 1, '.');
    return (x.sign ? "-" : "") + d + " x 10 ^ " + std::to_string(v.size() - 1);
}

// --------------------------------------------------------------- BigFrac ----

void BigFrac::normalize()
{
    if (denom.is_zero()) throw std::runtime_error("Division by zero");
    if (num.is_zero()) { denom = BigInt(1); return; }
    if (denom.get_sign()) { num = -num; denom = -denom; }
    const BigInt g = GCD(num, denom);
    if (g != BigInt(1)) { num /= g; denom /= g; }
}

BigFrac::BigFrac(const BigInt& n) : num(n) {}

BigFrac::BigFrac(const BigInt& n, const BigInt& d) : num(n), denom(d) { normalize(); }

const BigInt& BigFrac::get_numerator() const { return num; }
const BigInt& BigFrac::get_denominator() const { return denom; }

std::ostream& operator<<(std::ostream& out, const BigFrac& x)
{
    return out << (x.num.to_string() + " / " + x.denom.to_string());
}

BigFrac& BigFrac::operator+=(const BigFrac& x) { *this = *this + x; return *this; }
BigFrac& BigFrac::operator-=(const BigFrac& x) { *this = *this - x; return *this; }
BigFrac& BigFrac::operator*=(const BigFrac& x) { *this = *this * x; return *this; }
BigFrac& BigFrac::operator/=(const BigFrac& x) { *this = *this / x; return *this; }
BigFrac& BigFrac::operator^=(const int x) { *this = *this ^ x; return *this; }

BigFrac operator+(const BigFrac& x, const BigFrac& y)
{
    // Knuth, TAOCP 4.5.1: work with gcd of the denominators to keep numbers small.
    const BigInt g = GCD(x.denom, y.denom);
    if (g == BigInt(1))
    {
        BigFrac z(BigFrac::Raw{}, x.num * y.denom + y.num * x.denom, x.denom * y.denom);
        if (z.num.is_zero()) z.denom = BigInt(1);
        return z;
    }
    const BigInt xd = x.denom / g, yd = y.denom / g;
    const BigInt t = x.num * yd + y.num * xd;
    if (t.is_zero()) return BigFrac();
    const BigInt g2 = GCD(t, g);
    return BigFrac(BigFrac::Raw{}, t / g2, xd * (y.denom / g2));
}

BigFrac operator-(const BigFrac& x, const BigFrac& y) { return x + (-y); }

BigFrac operator-(const BigFrac& x)
{
    BigFrac z(x);
    z.num = -z.num;
    return z;
}

BigFrac operator*(const BigFrac& x, const BigFrac& y)
{
    if (x.num.is_zero() || y.num.is_zero()) return BigFrac();
    // Cross-reduce first so the result is already in lowest terms.
    const BigInt g1 = GCD(x.num, y.denom), g2 = GCD(y.num, x.denom);
    return BigFrac(BigFrac::Raw{}, (x.num / g1) * (y.num / g2), (x.denom / g2) * (y.denom / g1));
}

BigFrac operator/(const BigFrac& x, const BigFrac& y)
{
    if (y.num.is_zero()) throw std::runtime_error("Division by zero");
    BigInt n = y.denom, d = y.num;
    if (d.get_sign()) { n = -n; d = -d; }
    return x * BigFrac(BigFrac::Raw{}, std::move(n), std::move(d));
}

BigFrac operator^(const BigFrac& x, const int y)
{
    if (x.num.is_zero())
    {
        if (y == 0) throw std::domain_error("Indeterminate expression 0^0 encountered");
        if (y < 0) throw std::runtime_error("Division by zero");
        return BigFrac();
    }
    if (y == 0) return BigFrac(BigInt(1));
    const unsigned e = y < 0 ? 0u - static_cast<unsigned>(y) : static_cast<unsigned>(y);   // safe for INT_MIN
    BigInt n = powBig(x.num, e), d = powBig(x.denom, e);   // stays in lowest terms
    if (y < 0)
    {
        std::swap(n, d);
        if (d.get_sign()) { n = -n; d = -d; }
    }
    return BigFrac(BigFrac::Raw{}, std::move(n), std::move(d));
}

// Denominators are always positive, so cross-multiplication preserves order.
bool operator<(const BigFrac& x, const BigFrac& y) { return x.num * y.denom < y.num * x.denom; }
bool operator>(const BigFrac& x, const BigFrac& y) { return y < x; }
bool operator<=(const BigFrac& x, const BigFrac& y) { return !(y < x); }
bool operator>=(const BigFrac& x, const BigFrac& y) { return !(x < y); }
bool operator==(const BigFrac& x, const BigFrac& y) { return x.num == y.num && x.denom == y.denom; }
bool operator!=(const BigFrac& x, const BigFrac& y) { return !(x == y); }

BigFrac Abs(const BigFrac& x)
{
    BigFrac y(x);
    y.num = Abs(x.num);
    return y;
}

BigFrac Harmonic(const int n)
{
    if (n < 0) throw std::domain_error("Harmonic number of a negative integer");
    if (n == 0) return BigFrac();
    BigInt p, q;
    harmonicRange(1, n, p, q);   // binary splitting, reduced only once at the end
    return BigFrac(p, q);
}

std::string Approx(const BigFrac& x)
{
    if (x.num.is_zero()) return "0";
    const std::string sn = x.num.get_value(), sd = x.denom.get_value();
    long long exponent = static_cast<long long>(sn.size()) - static_cast<long long>(sd.size());

    // Leading 17 digits of each part give a mantissa accurate to double precision.
    std::string a = sn.substr(0, 17), b = sd.substr(0, 17);
    a.insert(1, 1, '.');
    b.insert(1, 1, '.');
    double m = std::stod(a) / std::stod(b);   // in (0.1, 10)
    if (m < 1.0) { m *= 10.0; --exponent; }

    std::ostringstream ss;
    ss.precision(16);
    ss << m;
    std::string ms = ss.str();
    if (ms == "10") { ms = "1"; ++exponent; }   // mantissa rounded up to 10

    return (x.num.get_sign() ? "-" : "") + ms + " x 10 ^ " + std::to_string(exponent);
}
