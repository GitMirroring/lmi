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

#include "so_attributes.hpp"

#include <ostream>
#include <vector>

class raw_cents {};

class LMI_SO currency
{
    friend class currency_test;
    friend class round_to_test;
    template<typename T> friend class round_to;
#if 1
    static constexpr int    cents_digits     = 2;
    static constexpr double cents_per_dollar = 100.0;
#endif // 1

  public:
    using data_type = double;

//  currency() : m_ {0} {} // prevents "constexpr currency zero {};"
    currency() = default;
//  currency(currency const&) = default;
//  ~currency() = default;
    explicit currency(data_type z, raw_cents) : m_ {z} {}

//  currency& operator=(currency const&) = default;

    currency& operator+=(currency const& z) {m_ += z.m_; return *this;}
    currency& operator-=(currency const& z) {m_ -= z.m_; return *this;}

    currency& operator*=(int z)             {m_ *= z; return *this;}

    data_type cents() const {return m_;}
    // !! possible underflow?
    double d() const {return m_ / cents_per_dollar;}

  private:
    data_type m_ = {0};
};

inline currency operator-(currency const& z)
{
    return currency(-z.cents(), raw_cents {});
}

inline bool operator==(currency const& lhs, currency const& rhs)
    {return lhs.cents() == rhs.cents();}
inline bool operator< (currency const& lhs, currency const& rhs)
    {return lhs.cents() <  rhs.cents();}
inline bool operator!=(currency const& lhs, currency const& rhs)
    {return !operator==(lhs, rhs);}
inline bool operator> (currency const& lhs, currency const& rhs)
    {return  operator< (rhs, lhs);}
inline bool operator<=(currency const& lhs, currency const& rhs)
    {return !operator> (lhs, rhs);}
inline bool operator>=(currency const& lhs, currency const& rhs)
    {return !operator< (lhs, rhs);}

inline currency operator+(currency const& lhs, currency const& rhs)
{
    return currency {lhs} += rhs;
}

inline currency operator-(currency const& lhs, currency const& rhs)
{
    return currency {lhs} += -currency {rhs};
}

inline currency operator*(currency const& lhs, int rhs)
{
    return currency {lhs} *= rhs;
}

inline currency operator*(int lhs, currency const& rhs)
{
    return currency {rhs} *= lhs;
}

inline double operator*(currency const& lhs, double rhs)
{
    return lhs.d() * rhs;
}

inline double operator*(double lhs, currency const& rhs)
{
    return lhs * rhs.d();
}

inline double operator/(currency const& lhs, double rhs)
{
    return lhs.d() / rhs;
}

#if 0 // really?
inline double operator/(double lhs, currency const& rhs)
{
    return lhs / rhs.d();
}
#endif // 0

static inline currency const C0 {{}, raw_cents {}};

inline std::ostream& operator<<(std::ostream& os, currency const& z)
{
    os << z.d(); return os;
}

inline std::vector<double> doubleize(std::vector<currency> const& z)
{
    std::vector<double> r;
    r.reserve(z.size());
    for(auto const& i : z)
        {
        r.push_back(i.d());
        }
    return r;
}
#endif // currency_hpp
