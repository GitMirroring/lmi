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

class raw_cents {};

class LMI_SO currency
{
    friend class currency_test;
    friend class round_to_test;
    template<typename T> friend class round_to;
    using data_type=double;
#if 1
    static constexpr int cents_digits     = 2;
    static constexpr int cents_per_dollar = 100;
#endif // 1

  public:
    currency() : m_ {0} {}
    explicit currency(data_type z, raw_cents) :m_ {z} {}

    currency& operator+=(currency const& z) {m_ += z.m_; return *this;}
// !! no--mutates (negates) *this
//  currency const& operator-() {m_ = -m_; return *this;}
    currency const operator-() const {return currency(-cents(), raw_cents {});}

    data_type cents() const {return m_;}
    // !! possible underflow?
    double d() const {return m_ / cents_per_dollar;}

  private:
    data_type m_;
};

bool operator==(currency const& lhs, currency const& rhs)
{
    return lhs.cents() == rhs.cents();
}

currency const operator+(currency const& lhs, currency const& rhs)
{
    return currency {lhs} += rhs;
}

currency const operator-(currency const& lhs, currency const& rhs)
{
    return currency {lhs} += -currency {rhs};
}

static inline currency const C0 {{}, raw_cents {}};

std::ostream& operator<<(std::ostream& os, currency const& z)
{
    os << z.d(); return os;
}
#endif // currency_hpp
