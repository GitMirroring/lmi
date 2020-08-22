// Represent a currency amount exactly as integral cents--unit test.
//
// Copyright (C) 2016, 2017, 2018, 2019, 2020 Gregory W. Chicares.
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

#include "test_tools.hpp"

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
    currency a0;
    std::cout << a0 << std::endl;
    BOOST_TEST(0.00 == a0.operator double());
    BOOST_TEST(   0 == a0.m_);

// Figure out what to do about this:
//  currency a1(3.14);

    currency a1(3.25);
    BOOST_TEST(3.25 == a1.operator double());
    BOOST_TEST( 325 == a1.m_);
    BOOST_TEST(   0 == a1 * a0);
    a1 += a1;
    BOOST_TEST(6.50 == a1.operator double());
    BOOST_TEST( 650 == a1.m_);
    a1 *= a0;
    BOOST_TEST(0.00 == a1.operator double());
    BOOST_TEST(   0 == a1.m_);
// Not sure what this should do, if anything, but it prints "6.5".
std::cout << a1 << std::endl;

    currency a2 = currency(0.0) - a1;
    BOOST_TEST(-6.50 == a2.operator double());
    BOOST_TEST( -650 == a2.m_);
}

int test_main(int, char*[])
{
    currency_test::test();

    return EXIT_SUCCESS;
}
