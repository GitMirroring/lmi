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
#include "timer.hpp"

#include <numeric>
#include <vector>

int test_main(int, char*[])
{
    std::vector<long long int>v(10'000'000);
    std::iota(v.begin(), v.end(), 1);

    {
    Timer timer;
    unsigned long long int sum = 0LL;
    for(unsigned long long int j = 0; j < v.size(); ++j) sum += v.at(j);
    std::cout << sum << " sum with at()\n"
        << timer.stop().elapsed_msec_str() << std::endl;
    }

    {
    Timer timer;
    unsigned long long int sum = 0LL;
    for(unsigned long long int j = 0; j < v.size(); ++j) sum += v[j];
    std::cout << sum << " sum with []\n"
        << timer.stop().elapsed_msec_str() << std::endl;
    }

    {
    Timer timer;
    unsigned long long int sum = 0LL;
    for(auto const& i : v) sum += i;
    std::cout << sum << " sum with ranged-for\n"
        << timer.stop().elapsed_msec_str() << std::endl;
    }

    return 0;
}

