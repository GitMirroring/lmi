// Testing sandbox.
//
// Copyright (C) 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018, 2019, 2020, 2021 Gregory W. Chicares.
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

#include "test_tools.hpp"

#include <memory>

class X
{
  public:
    void x(int i) {x_ = i; x();}
    int x() const {return x_;}

  private:
    int x_ = {};
};

template<typename T>
class shared_ref
{
  public:
//  shared_ref(std::shared_ptr<T> const&  p) : p_ {p} {}
//  shared_ref(std::shared_ptr<T> const&& p) : p_ {std::move(p)} {}
    shared_ref(std::shared_ptr<T> p) : p_ {p} {if(!p) throw "null!";}

    operator T      &  () const {return *p_;}
    T&       operator()() const {return *p_;}
//  T const& operator()() const {return *p_;}
//  operator T const&  () const {return *p_;} // not useful?

  private:
    std::shared_ptr<T> p_;
};

int test_main(int, char*[])
{
    auto xp = std::make_shared<X>();
    shared_ref<X> xr = {xp};

    std::cout << "xp->x() is " << xp->x() << std::endl;
    xr().x(3);
    std::cout << "xp->x() is " << xp->x() << std::endl;
    std::cout << "xr().x() is " << xr().x() << std::endl;

    xp->x(5);
    std::cout << "xp->x() is " << xp->x() << std::endl;
    std::cout << "xr().x() is " << xr().x() << std::endl;
//  xr.x(); // operator T&() doesn't enable this syntax

    return 0;
}
