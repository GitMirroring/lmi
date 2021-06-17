// Root finding by Brent's method.
//
// Copyright (C) 2021 Gregory W. Chicares.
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

// Adapted from pseudocode on pages 93-94 of
//   Philipp O. J. Scherer
//   Computational Physics (2nd ed.)
//   ISBN 978-3-319-00400-6
// and corrected against Brent's original.

#ifndef zero2_hpp
#define zero2_hpp

#include "config.hpp"

#include "zero.hpp"

#include <cfloat>                       // DECIMAL_DIG
#include <cmath>                        // fabs(), pow()
#include <iostream>
#include <limits>

template<typename T>
inline T signum(T t)
{
    return (0 == t) ? 0 : std::signbit(t) ? -1 : 1;
}

/// A C++ equivalent of Brent's algol60 original, for reference only.
#if 0
/// A C++ equivalent of Brent's algol60 original, for reference only.

template<typename FunctionalType>
double brent_zero
    (double          a
    ,double          b
    ,double          t
    ,FunctionalType& f
    )
#endif // 0
template<typename FunctionalType>
double brent
    (double          a
    ,double          b
    ,double          t
    ,FunctionalType& f
    )
{
    static constexpr double epsilon   {std::numeric_limits<double>::epsilon()};
    interpolation_technique technique {interpolate_initialization};
std::cout.precision(21);

    double fa = f(a);
    double fb = f(b);
#if 0 // RECTIFIED
    // Brent: at top of loop (not bottom, as here):
    //   if fb and fc have the same sign, then swap a and c
    // this code seems to do something equivalent
    double fc = fa;   // Brent: = fb
    double c = a;     // likewise
#endif // 0
#if 1 // RECTIFIED
    double fc = fb;
    double c = b;
#endif // 1

    double d = b - a;
    double e = d;

//std::cout << " br " << ' ' << a << ' ' << b << ' ' << c << ' ' << fa << ' ' << fb << ' ' << fc << std::endl;

int j = 0;
    for(;;)
        {
#if 1 // RECTIFIED
        // Brent does this at the top
        if((0.0 < fb) == (0.0 < fc))
//          if(signum(fb) == signum(fc)) // should be equivalent
            {
            c = a;
            fc = fa;
            d = e = b - a;
            }
#endif // 1
        // if c is a better approximant than b, then exchange
        // Brent does the same, but it's confusing:
        //   it looks like a three-way shift
        //   but it actually wipes out the old 'a'
        if(std::fabs(fc) < std::fabs(fb))
            {
             a =  b;  b =  c;  c =  a;
            fa = fb; fb = fc; fc = fa;
            }
        // Brent: set 'tol' carefully--not just epsilon
//      double tol = epsilon; // RECTIFIED
        double tol = 2.0 * epsilon * std::fabs(b) + t;
        double m = 0.5 * (c - b);
        // Brent: '<=' rather than '<'
//      if(0.0 == fb || std::fabs(m) < tol) // RECTIFIED
        if(0.0 == fb || std::fabs(m) <= tol)
            {
            return b;
            }
        // bisect if previous iteration took too small a step or
        // produced no improvement
        // Brent: '<=' rather than '<' in second condition
//      if(std::fabs(e) < tol || std::fabs(fa) < std::fabs(fb)) // RECTIFIED
        if(std::fabs(e) < tol || std::fabs(fa) <= std::fabs(fb))
            {
            technique = interpolate_bisection0;
            d = e = m;
            }
        // else try interpolating
        else
            {
            double p, q;
            // Brent: store fb/fa for later use--avoid numerical problems?
            if(a == c)
            // linear
                {
                technique = interpolate_linear;
                p = 2.0 * m * fb / fa;
                // Brent: opposite sign
//              q = (fb - fa) / fa; // PARTLY RECTIFIED
                q = (fa - fb) / fa;
                }
            else
            // inverse quadratic
                {
                technique = interpolate_inverse_quadratic;
                // Brent: arrange differently--avoid numerical problems?
                p = 2.0 * m * fb * (fa - fb) / (fc * fc) - (b - a) * fb * (fb - fc) / (fa * fc);
                q = (fa / fc - 1.0) * (fb / fc - 1.0) * (fb / fa - 1.0);
                }
            // force 'p' to be positive
            // Brent: '<' rather than '<='
            if(0.0 <= p)
                {q = -q;}
            else
                {p = -p;}
            // store previous step
            double s = e;
            e = d;
            if
                // Brent: absolute value |tol * q|
                (  2.0 * p < 3.0 * m * q - tol * q
                && p < std::fabs(0.5 * s * q)
                )
                {
                d = p / q;
                }
            else
                {
                d = e = m;
                }
            } // closing brace not evident in textbook

        a = b;
        fa = fb;
        if(tol < std::fabs(d))
            {
            b += d;
            }
        else
            {
            // Brent: adds 'tol' if 0==m
            b += tol * signum(m);
            }
        fb = f(b);
//std::cout << ++j << " br " << ' ' << a << ' ' << b << ' ' << c << ' ' << "IBLcQb"[technique] << ' ' << b << std::endl;
std::cout << ++j << " br " << "IBLcQb"[technique] << ' ' << b << std::endl;
#if 0 // RECTIFIED
        // Brent does this at the top
        if((0.0 < fb) == (0.0 < fc))
//          if(signum(fb) == signum(fc)) // should be equivalent
            {
            c = a;
            fc = fa;
            e = d = b - a;
            }
#endif // 0
        }
}

#endif // zero2_hpp
