// Represent a currency amount exactly as integral cents--unit test.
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

#include "pchfile.hpp"

#include "currency.hpp"

#include "round_to.hpp"
#include "test_tools.hpp"

#include <limits>
#include <sstream>

namespace
{
    round_to<double> const round_to_nearest_cent(2, r_to_nearest);
} // Unnamed namespace.

class currency_test
{
  public:
    static void test();

  private:
    static void test_something();
};

void currency_test::test()
{
    test_something();
}

void currency_test::test_something()
{
    // default ctor
    currency const a0;
    BOOST_TEST(0.00 == a0.d());
    BOOST_TEST(   0 == a0.m_);
    // operator==()
    BOOST_TEST(  C0 == a0);
    //
    constexpr currency zero {};

// Figure out what to do about this:
//  currency a1(3.14);
// It seems best to provide no converting ctor:
//  currency a1(3.25);

    // explicit ctor
    // 3.25 is an exact binary constant
    currency a1(325, raw_cents{});
    BOOST_TEST_EQUAL( 325, a1.m_);
    // cents()
    BOOST_TEST_EQUAL( 325, a1.cents());
    // d()
    BOOST_TEST_EQUAL(3.25, a1.d());

    // copy ctor
    currency copy0 = a1;
    BOOST_TEST_EQUAL( 325, copy0.m_);
    currency copy1 {a1};
    BOOST_TEST_EQUAL( 325, copy1.m_);

    // operator+=()
    a1 += a1;
    BOOST_TEST_EQUAL(6.50, a1.d());
    BOOST_TEST_EQUAL( 650, a1.m_);
    // operator-=()
    a1 -= currency {12.5, raw_cents {}};
    BOOST_TEST_EQUAL(6.375, a1.d());
    BOOST_TEST_EQUAL(637.5, a1.m_);
    a1 += currency {12.5, raw_cents {}}; // [having to reset this here is regrettable]

    // unary operator-()
    -a1;
    // make sure that didn't mutate the object
    // (making it a nonmember makes that mistake less likely)
    BOOST_TEST_EQUAL(6.50, a1.d());
    BOOST_TEST_EQUAL( 650, a1.m_);
    BOOST_TEST_EQUAL(-6.50, (-a1).d());
    BOOST_TEST_EQUAL( -650, (-a1).m_);

    // binary operator+()
    currency a2 = currency() + a1 + a1;
    BOOST_TEST_EQUAL(13.00, a2.d());
    BOOST_TEST_EQUAL( 1300, a2.m_);

    // binary operator-()
    a2 = currency() - a1;
    BOOST_TEST_EQUAL(-6.50, a2.d());
    BOOST_TEST_EQUAL( -650, a2.m_);
    a2 = C0 - a1;
    BOOST_TEST_EQUAL(-6.50, a2.d());
    BOOST_TEST_EQUAL( -650, a2.m_);
    // unary operator-() [bis]
    a2 = -a1;
    BOOST_TEST_EQUAL(-6.50, a2.d());
    BOOST_TEST_EQUAL( -650, a2.m_);

    // int * currency returns currency
    currency const mult2 {3125, raw_cents {}};
    BOOST_TEST_EQUAL(1000.0, (32 * mult2).d());
    BOOST_TEST_EQUAL(100000, (mult2 * 32).m_);

    // double * currency returns double
    BOOST_TEST_EQUAL(1000.0, 32.0 * mult2);
    BOOST_TEST_EQUAL(1000.0, mult2 * 32.0);

    // currency / double returns double
    currency const div2 {3300, raw_cents {}};
    BOOST_TEST_EQUAL(1.0, div2 / 33);

    // operator<<()
    // 1/64 is an exact binary constant, with so few digits that it
    // must print with full precision by default
    currency const a3 {0.015625, raw_cents {}};
    std::ostringstream oss;
    oss << a3;
    BOOST_TEST_EQUAL("0.00015625", oss.str());

    // relops
    BOOST_TEST(  C0 == a0);
    BOOST_TEST(  a3 == a3);
    BOOST_TEST(  a0 <  a3);
    BOOST_TEST(  a0 <= a3);
    BOOST_TEST(  a3 <= a3);
    BOOST_TEST(  a3 >  a0);
    BOOST_TEST(  a3 >= a0);
    BOOST_TEST(  a3 >= a3);

    // round_to<>.c()
    double d0 = 123.99999999999;
    currency c0 = round_to_nearest_cent.c(d0);
    BOOST_TEST_EQUAL(12400, c0.m_);
    double d1 = 1.0 + std::numeric_limits<double>::epsilon();
    currency c1 = round_to_nearest_cent.c(d1);
    BOOST_TEST_EQUAL(100, c1.m_);
    double d2 = 1.0 - std::numeric_limits<double>::epsilon();
    currency c2 = round_to_nearest_cent.c(d2);
    BOOST_TEST_EQUAL(100, c2.m_);

#if 0
    // This is curious, but may not belong here.
//  double big_num = nonstd::power(2.0, 53);
    double big_num = 1.0e100;
    currency::data_type big_int1 =   1.0 * big_num;
    BOOST_TEST_EQUAL(1.0e100, big_int1);
    currency::data_type big_int2 =  10.0 * big_num;
    BOOST_TEST_EQUAL(1.0e101, big_int2);
    currency::data_type big_int3 = 100.0 * big_num;
    BOOST_TEST_EQUAL(1.0e102, big_int3);
    round_to_nearest_cent.c(d0);
    std::cout << std::fixed;
std::cout << big_int3 << '\n' << 1.0e102 << '\n' << big_int3 - 1.0e102 << std::endl;

    BOOST_TEST_THROW
        (round_to_nearest_cent.c(big_num / 1000.0)
        ,std::runtime_error
        ,"Cast would transgress upper limit."
        );

    double too_big = std::numeric_limits<double>::max();
    BOOST_TEST_THROW
        (round_to_nearest_cent.c(too_big)
        ,std::runtime_error
//      ,"Cast would transgress upper limit."
        ,"Cannot cast infinite to integral."
        );
#endif // 0

    // quodlibet
    currency b0 = round_to_nearest_cent.c(464.180000000000006821);
    currency b1 = round_to_nearest_cent.c(263.01999999999998181);
    currency b2 = round_to_nearest_cent.c(0.0);
    b2 += b0;
    b2 += b1;
    currency b3 = b0 + b1;
    BOOST_TEST_EQUAL(b2.cents(), b3.cents());
    BOOST_TEST_EQUAL(b2, b3);
}

int test_main(int, char*[])
{
    currency_test::test();

    return EXIT_SUCCESS;
}
