// Miscellaneous mathematical operations as function objects--unit test.
//
// Copyright (C) 2005, 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018, 2019, 2020 Gregory W. Chicares.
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

#include "pchfile.hpp"

#include "math_functions.hpp"

#include "fenv_lmi.hpp"
#include "materially_equal.hpp"
#include "miscellany.hpp"               // stifle_warning_for_unused_value()
#include "test_tools.hpp"
#include "timer.hpp"

#include <algorithm>                    // min()
#include <cmath>                        // isnan(), pow()
#include <iomanip>
#include <limits>
#include <type_traits>

// https://sourceware.org/git/?p=glibc.git;a=blob;f=sysdeps/generic/math_private.h;h=9296324d24faea9b2a19d8402a0ea72a0121e56e;hb=HEAD58

typedef union
{
  double value;
  struct
  {
    uint32_t lsw;
    uint32_t msw;
  } parts;
  uint64_t word;
} ieee_double_shape_type;

////#ifndef GET_HIGH_WORD
#if !defined GET_HIGH_WORD
# define GET_HIGH_WORD(i,d)                                     \
do {                                                            \
  ieee_double_shape_type gh_u;                                  \
  gh_u.value = (d);                                             \
  (i) = gh_u.parts.msw;                                         \
} while (0)
#endif

/* Get the less significant 32 bit int from a double.  */

////#ifndef GET_LOW_WORD
#if !defined GET_LOW_WORD
# define GET_LOW_WORD(i,d)                                      \
do {                                                            \
  ieee_double_shape_type gl_u;                                  \
  gl_u.value = (d);                                             \
  (i) = gl_u.parts.lsw;                                         \
} while (0)
#endif

/* Set the more significant 32 bits of a double from an int.  */
////#ifndef SET_HIGH_WORD
#if !defined SET_HIGH_WORD
#define SET_HIGH_WORD(d,v)                                      \
do {                                                            \
  ieee_double_shape_type sh_u;                                  \
  sh_u.value = (d);                                             \
  sh_u.parts.msw = (v);                                         \
  (d) = sh_u.value;                                             \
} while (0)
#endif

// https://sourceware.org/git/?p=glibc.git;a=blob;f=sysdeps/ieee754/dbl-64/s_expm1.c;h=8f1c95bd04bdb0bc44113c13b62c58c75c106a3f;hb=HEAD

#include <errno.h>
#include <float.h>
#include <math.h>
////#include <math-barriers.h>
////#include <math_private.h>
////#include <math-underflow.h>
////#include <libm-alias-double.h>

#define one Q[0]
static const double
  huge = 1.0e+300,
  tiny = 1.0e-300,
  o_threshold = 7.09782712893383973096e+02,  /* 0x40862E42, 0xFEFA39EF */
  ln2_hi = 6.93147180369123816490e-01,       /* 0x3fe62e42, 0xfee00000 */
  ln2_lo = 1.90821492927058770002e-10,       /* 0x3dea39ef, 0x35793c76 */
  invln2 = 1.44269504088896338700e+00,       /* 0x3ff71547, 0x652b82fe */
/* scaled coefficients related to expm1 */
  Q[] = { 1.0, -3.33333333333331316428e-02, /* BFA11111 111110F4 */
          1.58730158725481460165e-03, /* 3F5A01A0 19FE5585 */
          -7.93650757867487942473e-05, /* BF14CE19 9EAADBB7 */
          4.00821782732936239552e-06, /* 3ED0CFCA 86E65239 */
          -2.01099218183624371326e-07 }; /* BE8AFDB7 6E09C32D */

double
////_ _ expm1 (double x)
glibc_expm1 (double x)
{
  double y, hi, lo, c, t, e, hxs, hfx, r1, h2, h4, R1, R2, R3;
  int32_t k, xsb;
  uint32_t hx;

  GET_HIGH_WORD (hx, x);
  xsb = hx & 0x80000000;                /* sign bit of x */
  if (xsb == 0)
    y = x;
  else
    y = -x;                             /* y = |x| */
  hx &= 0x7fffffff;                     /* high word of |x| */

  /* filter out huge and non-finite argument */
  if (hx >= 0x4043687A)                         /* if |x|>=56*ln2 */
    {
      if (hx >= 0x40862E42)                     /* if |x|>=709.78... */
        {
          if (hx >= 0x7ff00000)
            {
              uint32_t low;
              GET_LOW_WORD (low, x);
              if (((hx & 0xfffff) | low) != 0)
                return x + x;            /* NaN */
              else
                return (xsb == 0) ? x : -1.0;    /* exp(+-inf)={inf,-1} */
            }
          if (x > o_threshold)
            {
////          _ _ set_errno (ERANGE);
////          _set_errno (ERANGE); // nonportable msw-ism
              return huge * huge;   /* overflow */
            }
        }
      if (xsb != 0)      /* x < -56*ln2, return -1.0 with inexact */
        {
////      math_force_eval (x + tiny);           /* raise inexact */
          return tiny - one;            /* return -1 */
        }
    }

  /* argument reduction */
  if (hx > 0x3fd62e42)                  /* if  |x| > 0.5 ln2 */
    {
      if (hx < 0x3FF0A2B2)              /* and |x| < 1.5 ln2 */
        {
          if (xsb == 0)
            {
              hi = x - ln2_hi; lo = ln2_lo;  k = 1;
            }
          else
            {
              hi = x + ln2_hi; lo = -ln2_lo;  k = -1;
            }
        }
      else
        {
////      k = invln2 * x + ((xsb == 0) ? 0.5 : -0.5);
          k = static_cast<int32_t>(invln2 * x + ((xsb == 0) ? 0.5 : -0.5));
          t = k;
          hi = x - t * ln2_hi;          /* t*ln2_hi is exact here */
          lo = t * ln2_lo;
        }
      x = hi - lo;
      c = (hi - x) - lo;
    }
  else if (hx < 0x3c900000)             /* when |x|<2**-54, return x */
    {
////  math_check_force_underflow (x);
      t = huge + x;     /* return x with inexact flags when x!=0 */
      return x - (t - (huge + x));
    }
  else
    k = 0;

  /* x is now in primary range */
  hfx = 0.5 * x;
  hxs = x * hfx;
  R1 = one + hxs * Q[1]; h2 = hxs * hxs;
  R2 = Q[2] + hxs * Q[3]; h4 = h2 * h2;
  R3 = Q[4] + hxs * Q[5];
  r1 = R1 + h2 * R2 + h4 * R3;
  t = 3.0 - r1 * hfx;
  e = hxs * ((r1 - t) / (6.0 - x * t));
  if (k == 0)
    return x - (x * e - hxs);                   /* c is 0 */
  else
    {
      e = (x * (e - c) - c);
      e -= hxs;
      if (k == -1)
        return 0.5 * (x - e) - 0.5;
      if (k == 1)
        {
          if (x < -0.25)
            return -2.0 * (e - (x + 0.5));
          else
            return one + 2.0 * (x - e);
        }
      if (k <= -2 || k > 56)         /* suffice to return exp(x)-1 */
        {
          uint32_t high;
          y = one - (e - x);
          GET_HIGH_WORD (high, y);
          SET_HIGH_WORD (y, high + (k << 20));  /* add k to y's exponent */
          return y - one;
        }
      t = one;
      if (k < 20)
        {
          uint32_t high;
          SET_HIGH_WORD (t, 0x3ff00000 - (0x200000 >> k));    /* t=1-2^-k */
          y = t - (e - x);
          GET_HIGH_WORD (high, y);
          SET_HIGH_WORD (y, high + (k << 20));  /* add k to y's exponent */
        }
      else
        {
          uint32_t high;
          SET_HIGH_WORD (t, ((0x3ff - k) << 20));       /* 2^-k */
          y = x - (e + t);
          y += one;
          GET_HIGH_WORD (high, y);
          SET_HIGH_WORD (y, high + (k << 20));  /* add k to y's exponent */
        }
    }
  return y;
}
////libm_alias_double (_ _ expm1, expm1)

// https://sourceware.org/git/?p=glibc.git;a=blob;f=sysdeps/ieee754/dbl-64/s_log1p.c;h=e6476a826039ea8c8f2ac66133448b8c33c966c4;hb=HEAD

////#include <float.h>
////#include <math.h>
////#include <math-barriers.h>
////#include <math_private.h>
////#include <math-underflow.h>
////#include <libc-diag.h>

# define glibc_unlikely(cond) (cond)

static const double
//// already defined above:
////  ln2_hi = 6.93147180369123816490e-01,  /* 3fe62e42 fee00000 */
////  ln2_lo = 1.90821492927058770002e-10,  /* 3dea39ef 35793c76 */
  two54 = 1.80143985094819840000e+16,   /* 43500000 00000000 */
  Lp[] = { 0.0, 6.666666666666735130e-01, /* 3FE55555 55555593 */
           3.999999999940941908e-01, /* 3FD99999 9997FA04 */
           2.857142874366239149e-01, /* 3FD24924 94229359 */
           2.222219843214978396e-01, /* 3FCC71C5 1D8E78AF */
           1.818357216161805012e-01, /* 3FC74664 96CB03DE */
           1.531383769920937332e-01, /* 3FC39A09 D078C69F */
           1.479819860511658591e-01 }; /* 3FC2F112 DF3E5244 */

static const double zero = 0.0;

double
//// _ _ log1p (double x)
glibc_log1p (double x)
{
  double hfsq, f, c, s, z, R, u, z2, z4, z6, R1, R2, R3, R4;
  int32_t k, hx, hu, ax;

  GET_HIGH_WORD (hx, x);
  ax = hx & 0x7fffffff;

  k = 1;
  if (hx < 0x3FDA827A)                          /* x < 0.41422  */
    {
      //// name had double-underscore prefix
      if (glibc_unlikely (ax >= 0x3ff00000))           /* x <= -1.0 */
        {
          if (x == -1.0)
            return -two54 / zero;               /* log1p(-1)=-inf */
          else
            return (x - x) / (x - x);           /* log1p(x<-1)=NaN */
        }
      //// name had double-underscore prefix
      if (glibc_unlikely (ax < 0x3e200000))           /* |x| < 2**-29 */
        {
////      math_force_eval (two54 + x);          /* raise inexact */
          if (ax < 0x3c900000)                  /* |x| < 2**-54 */
            {
////          math_check_force_underflow (x);
              return x;
            }
          else
            return x - x * x * 0.5;
        }
////  if (hx > 0 || hx <= ((int32_t) 0xbfd2bec3))
      if (hx > 0 || hx <= (static_cast<int32_t>(0xbfd2bec3)))
        {
          k = 0; f = x; hu = 1;
        }                       /* -0.2929<x<0.41422 */
    }
  //// name had double-underscore prefix
  else if (glibc_unlikely (hx >= 0x7ff00000))
    return x + x;
  if (k != 0)
    {
      if (hx < 0x43400000)
        {
          u = 1.0 + x;
          GET_HIGH_WORD (hu, u);
          k = (hu >> 20) - 1023;
          c = (k > 0) ? 1.0 - (u - x) : x - (u - 1.0); /* correction term */
          c /= u;
        }
      else
        {
          u = x;
          GET_HIGH_WORD (hu, u);
          k = (hu >> 20) - 1023;
          c = 0;
        }
      hu &= 0x000fffff;
      if (hu < 0x6a09e)
        {
          SET_HIGH_WORD (u, hu | 0x3ff00000);   /* normalize u */
        }
      else
        {
          k += 1;
          SET_HIGH_WORD (u, hu | 0x3fe00000);   /* normalize u/2 */
          hu = (0x00100000 - hu) >> 2;
        }
      f = u - 1.0;
    }
  hfsq = 0.5 * f * f;
  if (hu == 0)          /* |f| < 2**-20 */
    {
      if (f == zero)
        {
          if (k == 0)
            return zero;
          else
            {
              c += k * ln2_lo; return k * ln2_hi + c;
            }
        }
      R = hfsq * (1.0 - 0.66666666666666666 * f);
      if (k == 0)
        return f - R;
      else
        return k * ln2_hi - ((R - (k * ln2_lo + c)) - f);
    }
  s = f / (2.0 + f);
  z = s * s;
  R1 = z * Lp[1]; z2 = z * z;
  R2 = Lp[2] + z * Lp[3]; z4 = z2 * z2;
  R3 = Lp[4] + z * Lp[5]; z6 = z4 * z2;
  R4 = Lp[6] + z * Lp[7];
  R = R1 + z2 * R2 + z4 * R3 + z6 * R4;
  if (k == 0)
    return f - (hfsq - s * (hfsq + R));
  else
    {
      /* With GCC 7 when compiling with -Os the compiler warns that c
         might be used uninitialized.  This can't be true because k
         must be 0 for c to be uninitialized and we handled that
         computation earlier without using c.  */
////  DIAG_PUSH_NEEDS_COMMENT;
////  DIAG_IGNORE_Os_NEEDS_COMMENT (7, "-Wmaybe-uninitialized");
      return k * ln2_hi - ((hfsq - (s * (hfsq + R) + (k * ln2_lo + c))) - f);
////  DIAG_POP_NEEDS_COMMENT;
    }
}

// Some of these tests may raise hardware exceptions. That means that
// edge cases are tested, not that the code tested is invalid for
// arguments that aren't ill conditioned.

namespace
{
// These naive implementations in terms of std::pow() are slower and
// less accurate than those in the header tested here.

template<typename T>
struct i_upper_12_over_12_from_i_naive
{
    static_assert(std::is_floating_point<T>::value);
    T operator()(T const& i) const
        {
        long double z = -1.0L + std::pow((1.0L + i), 1.0L / 12.0L);
        return static_cast<T>(z);
        }
};

template<typename T>
struct i_from_i_upper_12_over_12_naive
{
    static_assert(std::is_floating_point<T>::value);
    T operator()(T const& i) const
        {
        long double z = -1.0L + std::pow((1.0L + i), 12.0L);
        return static_cast<T>(z);
        }
};

template<typename T>
struct d_upper_12_from_i_naive
{
    static_assert(std::is_floating_point<T>::value);
    T operator()(T const& i) const
        {
        long double z = 12.0L * (1.0L - std::pow(1.0L + i, -1.0L / 12.0L));
        return static_cast<T>(z);
        }
};

template<typename T, int n>
struct net_i_from_gross_naive
{
    static_assert(std::is_floating_point<T>::value);
    T operator()(T const& i, T const& spread, T const& fee) const
        {
        static long double const reciprocal_n = 1.0L / n;
        long double z = std::pow
            (
            1.0L
            +   std::pow(1.0L + i,      reciprocal_n)
            -   std::pow(1.0L + spread, reciprocal_n)
            -                   fee   * reciprocal_n
            ,n
            );
        return static_cast<T>(z - 1.0L);
        }
};

template<typename T>
struct coi_rate_from_q_naive
{
    static_assert(std::is_floating_point<T>::value);
    T operator()(T const& q, T const& max_coi) const
        {
        if(0.0 == q)
            {
            return 0.0;
            }
        else if(1.0 <= q)
            {
            return max_coi;
            }
        else
            {
            long double monthly_q = 1.0L - std::pow(1.0L - q, 1.0L / 12.0L);
            return std::min
                (max_coi
                ,static_cast<T>(monthly_q / (1.0L - monthly_q))
                );
            }
        }
};

template<typename T, int n>
struct i_upper_n_over_n_from_i_naive
{
    static_assert(std::is_floating_point<T>::value);
    T operator()(T const& i) const
        {
        return T(-1) + std::pow((T(1) + i), T(1) / n);
        }
};

// This implementation uses std::expm1() and std::log1p() for type T,
// rather than the long double functions used in production.

template<typename T, int n>
struct i_upper_n_over_n_from_i_T
{
    static_assert(std::is_floating_point<T>::value);
    T operator()(T const& i) const
        {
        static T const reciprocal_n = T(1) / n;
        return std::expm1(std::log1p(i) * reciprocal_n);
        }
};

// This implementation uses glibc's expm1() and log1p().

template<typename T, int n>
struct i_upper_n_over_n_from_i_glibc
{
    static_assert(std::is_floating_point<T>::value);
    T operator()(T const& i) const
        {
        static T const reciprocal_n = T(1) / n;
        return glibc_expm1(glibc_log1p(i) * reciprocal_n);
        }
};
} // Unnamed namespace.

/// This function isn't a unit test per se. Its purpose is to show
/// how a sample calculation is affected by
///   exponential versus power method, and
///   hardware precision (on supported platforms).
///
/// Define f(i,m) = (1+i)^(1/m) - 1, i.e., "i upper m over m".
/// Let i0 = 0.0004 (forty bp).
/// Let i1 = f(i0, 365)
/// Then the number calculated here is f(-i1, 1/365).

void sample_results()
{
    fenv_initialize();
    std::cout.setf(std::ios_base::fixed, std::ios_base::floatfield);
    std::cout.precision(25);
    std::cout
        << "\nDaily rate corresponding to 1% annual interest"
        << ", by various methods:\n"
        << "        000000000111111111122\n"
        << "        123456789012345678901\n"
        << "  " << i_upper_n_over_n_from_i      <long double,365>()(0.01)
        << "  method in production\n"
        ;
#if defined LMI_X87
    fenv_precision(fe_ldblprec);
    std::cout
        << "  " << i_upper_n_over_n_from_i_T    <long double,365>()(0.01)
        << "  long double precision, std::expm1 and std::log1p\n"
        << "  " << i_upper_n_over_n_from_i_naive<long double,365>()(0.01)
        << "  long double precision, std::pow\n"
        ;

    fenv_initialize();
    fenv_precision(fe_dblprec);
#endif // defined LMI_X87
    std::cout
        << "  " << i_upper_n_over_n_from_i_T    <double,365>()(0.01)
        << "  double precision, std::expm1 and std::log1p\n"
        << "  " << i_upper_n_over_n_from_i_naive<double,365>()(0.01)
        << "  double precision, std::pow\n"
        << "  " << i_upper_n_over_n_from_i_glibc<double,365>()(0.01)
        << "  double precision, glibc_expm1 and glibc_log1p\n"
        ;

    fenv_initialize();
}

// These 'meteN' functions perform the same set of operations using
// different implementations.

// This implementation naively uses std::pow(); it is both slower and
// less inaccurate than an alternative using std::expm1() and std::log1p().
void mete0()
{
  for(int i = 0; i < 100000; ++i)
    {
    double volatile x;
    stifle_warning_for_unused_value(x);
    x = i_upper_12_over_12_from_i_naive<double>()(0.04);
    x = i_from_i_upper_12_over_12_naive<double>()(0.04);
    x = d_upper_12_from_i_naive        <double>()(0.04);
    x = net_i_from_gross_naive<double,365>()(0.04, 0.007, 0.003);
    }
}

// This implementation uses production functors.
void mete1()
{
  for(int i = 0; i < 100000; ++i)
    {
    double volatile x;
    stifle_warning_for_unused_value(x);
    x = i_upper_12_over_12_from_i<double>()(0.04);
    x = i_from_i_upper_12_over_12<double>()(0.04);
    x = d_upper_12_from_i        <double>()(0.04);
    x = net_i_from_gross<double,365>()(0.04, 0.007, 0.003);
    }
}

void mete2()
{
  for(int i = 0; i < 100000; ++i)
    {
    double volatile x;
    stifle_warning_for_unused_value(x);
    x = i_upper_n_over_n_from_i_T<double,365>()(0.01);
    }
}

void mete3()
{
  for(int i = 0; i < 100000; ++i)
    {
    double volatile x;
    stifle_warning_for_unused_value(x);
    x = static_cast<double>(i_upper_n_over_n_from_i_T<long double,365>()(0.01));
    }
}

void mete4()
{
  for(int i = 0; i < 100000; ++i)
    {
    double volatile x;
    stifle_warning_for_unused_value(x);
    x = i_upper_n_over_n_from_i_glibc<double,365>()(0.01);
    }
}

void mete5()
{
  for(int i = 0; i < 100000; ++i)
    {
    }
}

void assay_speed()
{
    std::cout << "Speed tests:\n";
    std::cout << "  std::pow         " << TimeAnAliquot(mete0) << '\n';
    std::cout << "  std::expm1       " << TimeAnAliquot(mete1) << '\n';
    std::cout << "  double      i365 " << TimeAnAliquot(mete2) << '\n';
    std::cout << "  long double i365 " << TimeAnAliquot(mete3) << '\n';
    std::cout << "  expm1 glibc i365 " << TimeAnAliquot(mete4) << '\n';
    std::cout << "  empty function   " << TimeAnAliquot(mete5) << '\n';
}

int test_main(int, char*[])
{
    double      smallnumD = std::numeric_limits<double     >::min();
    double      bignumD   = std::numeric_limits<double     >::max();

    long double smallnumL = std::numeric_limits<long double>::min();
    long double bignumL   = std::numeric_limits<long double>::max();

    BOOST_TEST_EQUAL(2.0, greater_of<double>()(1.0, 2.0));
    BOOST_TEST_EQUAL(1.0, lesser_of <double>()(1.0, 2.0));

    // Test mean<>().

    BOOST_TEST_EQUAL(1.5, mean<double>()(1.0, 2.0));
    BOOST_TEST_EQUAL(smallnumD, mean<double>()(smallnumD, smallnumD));
    BOOST_TEST_EQUAL(bignumD  , mean<double>()(bignumD  , bignumD  ));

    BOOST_TEST_EQUAL(1.5, mean<long double>()(1.0, 2.0));
    BOOST_TEST_EQUAL(smallnumL, mean<long double>()(smallnumL, smallnumL));
    BOOST_TEST_EQUAL(bignumL  , mean<long double>()(bignumL  , bignumL  ));

    // Test outward_quotient().

    BOOST_TEST_EQUAL( 1, outward_quotient( 2,  2));
    BOOST_TEST_EQUAL( 1, outward_quotient( 1,  2));
    BOOST_TEST_EQUAL( 0, outward_quotient( 0,  2));
    BOOST_TEST_EQUAL(-1, outward_quotient(-1,  2));
    BOOST_TEST_EQUAL(-1, outward_quotient(-2,  2));

    BOOST_TEST_EQUAL(-1, outward_quotient( 2, -2));
    BOOST_TEST_EQUAL(-1, outward_quotient( 1, -2));
    BOOST_TEST_EQUAL( 0, outward_quotient( 0, -2));
    BOOST_TEST_EQUAL( 1, outward_quotient(-1, -2));
    BOOST_TEST_EQUAL( 1, outward_quotient(-2, -2));

    BOOST_TEST_EQUAL( 0ULL, outward_quotient( 0ULL,  2ULL));
    BOOST_TEST_EQUAL( 1ULL, outward_quotient( 1ULL,  2ULL));
    BOOST_TEST_EQUAL( 1ULL, outward_quotient( 2ULL,  2ULL));

    BOOST_TEST_EQUAL( 0, outward_quotient( 0,  3));
    BOOST_TEST_EQUAL( 1, outward_quotient( 1,  3));
    BOOST_TEST_EQUAL( 1, outward_quotient( 2,  3));
    BOOST_TEST_EQUAL( 1, outward_quotient( 3,  3));
    BOOST_TEST_EQUAL( 2, outward_quotient( 4,  3));
    BOOST_TEST_EQUAL( 2, outward_quotient( 5,  3));
    BOOST_TEST_EQUAL( 2, outward_quotient( 6,  3));
    BOOST_TEST_EQUAL( 3, outward_quotient( 7,  3));

    BOOST_TEST_EQUAL(INT_MIN, outward_quotient(INT_MIN,       1));
    BOOST_TEST_EQUAL(      1, outward_quotient(INT_MIN, INT_MIN));
    BOOST_TEST_EQUAL(     -1, outward_quotient(      1, INT_MIN));

    BOOST_TEST_EQUAL(INT_MAX, outward_quotient(INT_MAX,       1));
    BOOST_TEST_EQUAL(      1, outward_quotient(INT_MAX, INT_MAX));
    BOOST_TEST_EQUAL(      1, outward_quotient(      1, INT_MAX));

    BOOST_TEST_EQUAL(UINT_MAX, outward_quotient(UINT_MAX,       1u));
    BOOST_TEST_EQUAL(      1u, outward_quotient(UINT_MAX, UINT_MAX));
    BOOST_TEST_EQUAL(      1u, outward_quotient(      1u, UINT_MAX));

    // The language allows "false/true"; this is no sillier.
    BOOST_TEST_EQUAL(false, outward_quotient(false, true));

    BOOST_TEST_THROW
        (outward_quotient(1, 0)
        ,std::runtime_error
        ,"Assertion '0 != denominator' failed."
        );

    BOOST_TEST_THROW
        (outward_quotient(INT_MIN, -1)
        ,std::runtime_error
        ,lmi_test::what_regex("^Assertion.*failed")
        );

// Appropriately fails to compile due to conflicting types:
//  outward_quotient( 1, 1u);

// Appropriately fails to compile due to static assertion:
//  outward_quotient(1.0, 1.0);

    // Actuarial functions.

    // Test with 1 == 'n'.

    BOOST_TEST
        (materially_equal
            (0.04
            ,i_upper_n_over_n_from_i<double,1>()(0.04)
            )
        );

    BOOST_TEST
        (materially_equal
            (0.04
            ,i_from_i_upper_n_over_n<double,1>()(0.04)
            )
        );

    BOOST_TEST
        (materially_equal
            (0.04 / 1.04
            ,d_upper_n_from_i<double,1>()(0.04)
            )
        );

    // Test interest rate of -100%.

    BOOST_TEST_EQUAL(-1.0 , i_upper_12_over_12_from_i_naive<double>()(-1.0));
    BOOST_TEST_EQUAL(-1.0 , i_upper_12_over_12_from_i      <double>()(-1.0));
    BOOST_TEST_THROW
        (d_upper_12_from_i        <double>()(-1.0)
        ,std::range_error
        ,"i equals -100%."
        );

    // Test nonsensical interest rate of -101%.

    BOOST_TEST(std::isnan(i_upper_12_over_12_from_i_naive<double>()(-1.01)));
    BOOST_TEST_THROW
        (i_upper_12_over_12_from_i<double>()(-1.01)
        ,std::domain_error
        ,"i is less than -100%."
        );
    BOOST_TEST_THROW
        (d_upper_12_from_i        <double>()(-1.01)
        ,std::domain_error
        ,"i is less than -100%."
        );

    // Gross should equal net if decrements are both zero.

    BOOST_TEST
        (materially_equal
            (0.04
            ,net_i_from_gross_naive<double,365>()(0.04, 0.0, 0.0)
            )
        );

    BOOST_TEST
        (materially_equal
            (0.04
            ,net_i_from_gross<double,365>()(0.04, 0.0, 0.0)
            )
        );

    // Test exponential and power methods for approximate accuracy.

    BOOST_TEST
        (materially_equal
            (0.0032737397821988637 // Not very accurate.
            ,i_upper_12_over_12_from_i_naive<double>()(0.04)
            )
        );
    BOOST_TEST
        (materially_equal
            (0.0032737397821988642
            ,i_upper_12_over_12_from_i<double>()(0.04)
            )
        );

    BOOST_TEST
        (materially_equal
            (0.04
            ,i_from_i_upper_12_over_12_naive<double>()(0.0032737397821988642)
            )
        );
    BOOST_TEST
        (materially_equal
            (0.04
            ,i_from_i_upper_12_over_12<double>()(0.0032737397821988642)
            )
        );

    BOOST_TEST
        (materially_equal
            (0.039156688577251846
            ,d_upper_12_from_i_naive<double>()(0.04)
            )
        );
    BOOST_TEST
        (materially_equal
            (0.039156688577251846
            ,d_upper_12_from_i<double>()(0.04)
            )
        );

    // For small interest rates and frequent compounding, the
    // exponential method is more accurate than the naive power
    // method. In this example, the former has a relative error
    // on the order of 1e-15; the latter, only 1e-13 .

    BOOST_TEST
        (materially_equal
            (0.001
            ,net_i_from_gross_naive<double,365>()(0.001, 0.0, 0.0)
            ,1.0e-13
            )
        );
    BOOST_TEST
        (!materially_equal
            (0.001
            ,net_i_from_gross_naive<double,365>()(0.001, 0.0, 0.0)
            ,1.0e-14
            )
        );

    BOOST_TEST
        (materially_equal
            (0.001
            ,net_i_from_gross<double,365>()(0.001, 0.0, 0.0)
            ,1.0e-15
            )
        );

    assay_speed();

    sample_results();

    return 0;
}
