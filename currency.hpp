// Represent a currency amount exactly as integral cents.
//
// Copyright (C) 2016, 2017, 2018, 2019, 2020, 2021 Gregory W. Chicares.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA
//
// https://savannah.nongnu.org/projects/lmi
// email: <gchicares@sbcglobal.net>
// snail: Chicares, 186 Belle Woods Drive, Glastonbury CT 06033, USA

#ifndef currency_hpp
#define currency_hpp

#include "config.hpp"

#include "assert_lmi.hpp"
#include "bourn_cast.hpp"
////#include "round_to.hpp"

#include <cfenv>                        // fesetround()
#include <cmath>                        // nearbyint()
#include <cstdint>                      // int64_t
#include <iostream>                     // ostream
#include <vector>

#define CURRENCY_UNIT_IS_CENTS

//#define CURRENCY_HAS_INTEGER_DATATYPE

#if !defined CURRENCY_UNIT_IS_CENTS && defined CURRENCY_HAS_INTEGER_DATATYPE
#   error No can do!
#endif // !defined CURRENCY_UNIT_IS_CENTS && defined CURRENCY_HAS_INTEGER_DATATYPE

// Similar restrictions apply to these macros, but they'd be tedious
// to write. Use them only with floating-point dollars.
//#define MAKE_IT_FASTER
//#define MAKE_IT_EVEN_FASTER

#if !defined CURRENCY_HAS_INTEGER_DATATYPE
#   if defined __GNUC__
#       pragma GCC diagnostic push
#       pragma GCC diagnostic ignored "-Wuseless-cast"
#   endif // defined __GNUC__
#endif // !CURRENCY_HAS_INTEGER_DATATYPE

class raw_cents {}; // Tag class.

class currency
{
    friend std::ostream& operator<<(std::ostream&, currency const&);
    friend class currency_test;
    template<typename T> friend class round_to;
    friend class round_to_test;

#if defined CURRENCY_UNIT_IS_CENTS
    static constexpr int cents_digits = 2;
    static constexpr double cents_per_dollar = 100.0; // 10 ^ cents_digits
#else  // !defined CURRENCY_UNIT_IS_CENTS
    static constexpr int cents_digits = 0;
    static constexpr double cents_per_dollar =   1.0; // 10 ^ cents_digits
#endif // !defined CURRENCY_UNIT_IS_CENTS

  public:
#if defined CURRENCY_HAS_INTEGER_DATATYPE
    using data_type = std::int64_t;
#else  // !defined CURRENCY_HAS_INTEGER_DATATYPE
//  using data_type = long double;
    using data_type = double;
#endif // !defined CURRENCY_HAS_INTEGER_DATATYPE

    currency() = default;
    currency(currency const&) = default;
    ~currency() = default;

    // The extra, ignored argument ensures that this special-purpose
    // ctor ambiguates no other. (But that doesn't matter now that
    // there is no other non-default ctor.)
    //
    // CURRENCY !! Probably the first argument should be asserted to
    // have an exact integral value.
    explicit currency(data_type c, raw_cents) : m_ {c} {}
// Converting ctors are preferably avoided:
#if 0 // Apparently unused.
    explicit currency(int       i)            : m_ {from_int   (i)} {}
#endif // 0
// The underlying value 'm_' is intended to have an exact integral
// value. A naive conversion from (e.g.) 3.14 would violate that
// eminently desirable postcondition; a more complicated one would
// either require cumbersome extra arguments to specify rounding, or
// use some built-in rounding rule that would be inappropriate in
// some circumstance. It seems better to avoid a converting ctor.
//
// Conversion from (e.g.) 3.5 would yield exactly 350 cents,
// satisfying the integral postcondition, but would require a runtime
// test that in practice would succeed so seldom that the idea is not
// worth pursuing.
//  explicit currency(double    d)            : m_ {from_double(d)} {}

    currency& operator=(currency const&) = default;

    double d() const {return to_double();}

    // Is this the ideal signature for this operator?
    currency operator-() const {return currency(-m_, raw_cents{});}

    currency& operator+=(currency z) {m_ += z.m_; return *this;}
    currency& operator-=(currency z) {m_ -= z.m_; return *this;}
    // There can be no operator*() that returns a result in dollars^2.

    // Mixed-mode arithmetic is generally to be avoided, but it is
    // safe to multiply currency by an integer such as twelve:
    // $1 monthly really does equal $12 annually. No operator/(int)
    // is provided because $1 annually doesn't equal any integral
    // number of cents per month.
    //
    // Ignore the possibility of overflow, at least for now:
    //  - multiplying by an enormous integer would be unreasonable;
    //  - C++ can't detect integer overflow very well anyway; and
    // ultimately this class might use a floating data_type, which is
    // highly unlikely to overflow on multiplication by an int.
    currency const& operator*=(int z) {m_ *= z; return *this;}

    data_type cents() const {return m_;}

  private:
#if 0 // Apparently unused.
    data_type from_int(int i) const
        {return cents_per_dollar * bourn_cast<data_type>(i);}
#endif // 0
    // Want something just slightly more permissive:
//  data_type from_double(double d) const {return bourn_cast<data_type>(100.0 * d);}
    // Far too permissive:
//  data_type from_double(double d) const {return static_cast<data_type>(100.0 * d);}
    // ...and a bit insidious:
//  data_type from_double(double d) const {return static_cast<data_type>(100.000000000001 * d);}
    // ...less bad:
//  data_type from_double(double d) const {return bourn_cast<data_type>(round(cents_per_dollar * d));}
#if !defined MAKE_IT_EVEN_FASTER
#   if defined CURRENCY_HAS_INTEGER_DATATYPE
    // Convert double <-> integer: prefer explicit rounding to
    // implicit truncation.
    data_type from_double(double d) const {return round(cents_per_dollar * d);}
    // Here, bourn_cast actually does something:
    double to_double() const {return bourn_cast<double>(m_) / cents_per_dollar;}
#   else  // !defined CURRENCY_HAS_INTEGER_DATATYPE
    // Converting double <-> double involves no implicit change.
    // Certainly 1.23 * 100.0 is unlikely to equal 123 exactly, but
    // that's why this conversion really should be avoided: instead
    // of calling some arbitrary rounding function here, something
    // suitable for the context should be used, e.g.:
    //   double d = loan_value()
    //   currency c = round_loan_.c(d);
//  data_type from_double(double d) const {return       cents_per_dollar * d ;}
    data_type from_double(double d) const
        {
//      LMI_ASSERT(cents_per_dollar * d == round(cents_per_dollar * d));
        return cents_per_dollar * d;
        }
    // Here, bourn_cast costs something, but does nothing:
//  double to_double() const {return bourn_cast<double>(m_) / cents_per_dollar;}
    double to_double() const {return static_cast<double>(m_) / cents_per_dollar;}
#   endif // !defined CURRENCY_HAS_INTEGER_DATATYPE
#else  // defined MAKE_IT_EVEN_FASTER
    data_type from_double(double d) const {return d;}
    double to_double() const {return m_;}
#endif // defined MAKE_IT_EVEN_FASTER
#if 0 // will a fwd decl be wanted somewhere?
    data_type round(double d) const
        {
        static round_to<double> const r(0, r_to_nearest);
        return static_cast<data_type>(r(d));
        }
#else // 1
    data_type round(double d) const
        {
#if !defined MAKE_IT_FASTER
        std::fesetround(FE_TONEAREST);
        return bourn_cast<data_type>(std::nearbyint(d));
#else  // defined MAKE_IT_FASTER
        static_assert(std::is_floating_point<data_type>::value);
        return d;
#endif // defined MAKE_IT_FASTER
        }
#endif // 1
    data_type m_ = {0};
};

inline bool operator==(currency const& lhs, currency const& rhs)
    {return lhs.cents() == rhs.cents();}
inline bool operator< (currency const& lhs, currency const& rhs)
    {return lhs.cents() <  rhs.cents();}
inline bool operator!=(currency const& lhs, currency const& rhs)
    {return !operator==(lhs,rhs);}
inline bool operator> (currency const& lhs, currency const& rhs)
    {return  operator< (rhs,lhs);}
inline bool operator<=(currency const& lhs, currency const& rhs)
    {return !operator> (lhs,rhs);}
inline bool operator>=(currency const& lhs, currency const& rhs)
    {return !operator< (lhs,rhs);}

inline currency operator+(currency lhs, currency rhs) {return lhs += rhs;}
inline currency operator-(currency lhs, currency rhs) {return lhs -= rhs;}

inline currency operator*(currency lhs, int    rhs) {return lhs *= rhs;}
inline currency operator*(int    lhs, currency rhs) {return rhs *= lhs;}

// There is deliberately no operator*=(double) or operator/=(double).
// These operators are safe because they return double. Yet because
// they are implicit, they hide conversions. At least the conversions
// they hide are the comparatively inexpensive and value-preserving
// to_double() instead of the expensive from_double() that does not
// preserve value. Probably either analogous additive operators should
// be provided, or these should not be provided.
inline double operator*(currency lhs, double rhs) {return lhs.d() *  rhs;}
inline double operator*(double lhs, currency rhs) {return lhs *  rhs.d();}
inline double operator/(currency lhs, double rhs) {return lhs.d() /  rhs;}
inline double operator/(double lhs, currency rhs) {return lhs /  rhs.d();}

inline std::ostream& operator<<(std::ostream& os, currency const& c)
{
    return os << c.to_double();
}

inline std::vector<double> doubleize(std::vector<currency> const& z)
{
    std::vector<double> r;
    r.reserve(z.size());
    for(auto const& i : z)
        r.push_back(i.d());
    return r;
}

/// Zero cents--akin to a user-defined literal.
///
/// UDLs seem less convenient because the obvious "0_c" is likely to
/// collide with some other UDL, and "currency::0_c" is too verbose.
/// "0_cents" may avoid both those problems, but "C0" is terser.
/// "C0" is chosen instead of "c0" only for the pixilated reason that
/// the capital letter looks kind of like a "0".

inline constexpr currency C0 = {};

#if !defined CURRENCY_HAS_INTEGER_DATATYPE
#   if defined __GNUC__
#       pragma GCC diagnostic pop
#   endif // defined __GNUC__
#endif // !CURRENCY_HAS_INTEGER_DATATYPE

#endif // currency_hpp
