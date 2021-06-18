// Root finding by Chandrupatla's method.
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

// Adapted from pseudocode on pages 95-97 of
//   Philipp O. J. Scherer
//   Computational Physics (2nd ed.)
//   ISBN 978-3-319-00400-6
// Scherer recommends this method over Brent's, though the evidence he
// gives is not strong. His graphs do show that it outperforms Brent's
// method when pure bisection also does.

#ifndef zero3_hpp
#define zero3_hpp

#include "config.hpp"

#include "zero.hpp"

#include <cfloat>                       // DECIMAL_DIG
#include <cmath>                        // fabs(), pow()
#include <iostream>
#include <limits>

#if 0
template<typename T>
inline T signum(T t)
{
    return (0 == t) ? 0 : std::signbit(t) ? -1 : 1;
}
#endif // 0

template<typename FunctionalType>
double chand
    (double          a
    ,double          b
    ,double          // t
    ,FunctionalType& f
    )
{
    static constexpr double epsilon   {std::numeric_limits<double>::epsilon()};
    interpolation_technique technique {interpolate_initialization};
std::cout.precision(21);

    // textbook swaps 'a' and 'b' here compared to its "brent" routine
    //   but that probably doesn't matter
    double fa = f(a);
    double fb = f(b);
    double c  = a;
    double fc = fa;
    double t = 0.5;

int j = 0;
    for(;;)
        {
        // 't' is coefficient for interpolating (linearly) by any technique
        double x = a + t * (b - a);
        double fx = f(x);
//std::cout << ++j << " ch " << "IBLcQb"[technique] << ' ' << x << std::endl;
std::cout << ++j << " ch " << "IBLcQb"[technique] << ' ' << t << ' ' << x << ' ' << fx << ' ' << a << ' ' << b << ' ' << c << std::endl;
        if(signum(fx) == signum(fa))
            {
            c = a;
            fc = fa;
            a = x;
            fa = fx; // textbook has weird capitalization on RHS
            }
        else
            {
            c = b;
            b = a;
            a = x;
            fc = fb;
            fb = fa;
            fa = fx;
            }
        double xm = a;
        double fm = fa;
        if(std::fabs(fb) < std::fabs(fa))
            {
            xm = b;
            fm = fb;
            }
        // textbook: 'epsM' and 'epsA' not defined
        double epsM = epsilon;
        double epsA = epsilon;
        double tol = 2.0 * epsM * std::fabs(xm) + epsA;
// Brent uses this:
//      double tol = 2.0 * epsilon * std::fabs(b) + t;
        double tl = tol / std::fabs(b - c);
        if(0.5 < tl || 0.0 == fm)
            {
            return xm;
            }
// specimen observed values:
// 0.0659374999999999961142 a
// 0.0406250000000000013878 b this is one end of the bracket
// 0.0912499999999999977796 c so this is the other end of the bracket
// 0.0447250871687336973292 true value
        double xi = (a - b) / (c - b);
        double phi = (fa - fb) / (fc - fb);
        if
            (  1.0 - std::sqrt(1.0 - xi) < phi
            && phi < std::sqrt(xi)
            )
            {
            technique = interpolate_inverse_quadratic;
            // textbook: really use 't'?
            t =
                  (fa / (fb - fa)) * (fc / (fb - fc))
                + ((c - a) / (b - a)) * (fa / (fc - fa)) * (fb / (fc - fb))
                ;
            }
        else
            {
            technique = interpolate_bisection0;
            t = 0.5;
            }
        // constrain t to (tl, 1-tl)
        if(t < tl)
            {t = tl;}
        if(1.0 - tl < t)
            {t = 1.0 - tl;}
        }
}

#endif // zero3_hpp
