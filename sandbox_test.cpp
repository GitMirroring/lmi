// Testing sandbox.
//
// Copyright (C) 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018 Gregory W. Chicares.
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
// http://savannah.nongnu.org/projects/lmi
// email: <gchicares@sbcglobal.net>
// snail: Chicares, 186 Belle Woods Drive, Glastonbury CT 06033, USA

#include "pchfile.hpp"

#include "test_tools.hpp"

#include <cmath>                        // floor(), log10()

#include <iomanip>
#include <ios>
#include <sstream>
#include <string>

template<typename T>
std::string floating_rep(T t)
{
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    int realsize = sizeof(T);
#if defined __GNUC__
    if(12 == realsize) realsize = 10;
#endif // defined __GNUC__
    unsigned char const* u = reinterpret_cast<unsigned char const*>(&t);
    for(int j = realsize - 1; 0 <= j; --j)
        oss << std::setw(2) << static_cast<int>(u[j]);
    return oss.str();
}

int test_main(int, char*[])
{
    std::cout
        << "Unsurprisingly, log10(10^24)/3.0 equals 8,"
        << "\nbut truncating that 8 in any of several ways makes it 7:"
        << "\n" << std::endl
        ;
    double const xyzzy = 999'999'999'999'999.0;
    double const a = std::log10(xyzzy);
    double const b = a / 3.0;
    double const c = std::floor(b);
    double const d = std::trunc(b);
    double const e = static_cast<int>(b);
    std::cout << "a: " << a << " ; b: " << b << " ; c: " << c << std::endl;
    std::cout << "a: " << a << ' ' << floating_rep(a) << std::endl;
    std::cout << "b: " << b << ' ' << floating_rep(b) << std::endl;
    std::cout << "c: " << c << ' ' << floating_rep(c) << std::endl;
    std::cout << "d: " << d << ' ' << floating_rep(d) << std::endl;
    std::cout << "e: " << e << ' ' << floating_rep(e) << std::endl;

    {
    std::cout
        << "\nThat seemed to be an excess-precision problem;"
        << "\nyet it still occurs with type 'long double'"
        << "\n(but the hex representation of that 8 looks weird):"
        << "\n" << std::endl
        ;
    long double const t = 1'000'000'000'000'000'000'000'000.0;
    long double const x =           (std::log10(t) / 3.0);
    long double const y = std::trunc(std::log10(t) / 3.0);
    std::cout << "x: " << x << ' ' << floating_rep(x) << std::endl;
    std::cout << "y: " << y << ' ' << floating_rep(y) << std::endl;
    }
    {
    std::cout
        << "\nIt still occurs with even with 'long double' C functions"
        << "\n(notably using log10l() instead of log10()):"
        << "\n" << std::endl
        ;
    long double const t = 1'000'000'000'000'000'000'000'000.0;
    long double const u = 1'000'000'000'000'000'000'000'000.0L;
    long double const x =            (   log10l(t) / 3.0);
    long double const y =      truncl(   log10l(t) / 3.0);
    std::cout << "t: " << t << ' ' << floating_rep(t) << std::endl;
    std::cout << "u: " << u << ' ' << floating_rep(u) << std::endl;
    std::cout << "x: " << x << ' ' << floating_rep(x) << std::endl;
    std::cout << "y: " << y << ' ' << floating_rep(y) << std::endl;
    }
    {
    std::cout
        << "\nThe explanation is that 10^24 is inexact: everything"
        << "\nseems to work as hoped if all arithmetic is performed"
        << "\nin long double precision, with long double library"
        << "\nfunctions, on a long double value initialized from"
        << "\na long double floating literal:"
        << "\n" << std::endl
        ;
    long double const t = 1'000'000'000'000'000'000'000'000.0;
    long double const u = 1'000'000'000'000'000'000'000'000.0L;
    long double const x =            (   log10l(u) / 3.0);
    long double const y =      truncl(   log10l(u) / 3.0);
    std::cout << "t: " << t << ' ' << floating_rep(t) << std::endl;
    std::cout << "u: " << u << ' ' << floating_rep(u) << std::endl;
    std::cout << "x: " << x << ' ' << floating_rep(x) << std::endl;
    std::cout << "y: " << y << ' ' << floating_rep(y) << std::endl;
    }

    return 0;
}

