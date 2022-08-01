// Testing sandbox.
//
// Copyright (C) 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018, 2019, 2020, 2021, 2022 Gregory W. Chicares.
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

#include "miscellany.hpp"               // stifle_unused_warning()
#include "test_tools.hpp"

#include <type_traits>

/// Induce ambiguity between a class's copy and move ctors.
///
/// If class T has both a copy and a move ctor, both of which can be
/// considered in overload resolution, then instantiating this:
///   T t {ambiguator<T>{}};
/// would be an error because neither ctor is better than the other.
/// However, detecting that ambiguity in this way:
///   bool equiplausible = !std::is_constructible_v<T, ambiguator<T>>
/// is not an error.
///
/// The clang-13 diagnostic for attempted instantiation would be:
///   error: call to constructor of 'T' is ambiguous
///   T t {ambiguator<T>{}};
///     ^ ~~~~~~~~~~~~~~~~~
///   note: candidate constructor (the implicit copy constructor)
///   note: candidate constructor (the implicit move constructor)

template<typename T>
struct ambiguator
{
    operator T const&();
    operator T&&();
};

// Terse alternatives
//   well_move_a5able  for  well_move_assignable
//   well_move_c8ible  for  well_move_constructible
// were considered, but they looked too much like
//   a Sable, c Bible

template<typename T> concept equiplausibly_constructible =
    !std::is_constructible_v<T,ambiguator<T>>;

template<typename T> concept equiplausibly_assignable =
    !std::is_assignable_v<T,ambiguator<T>>;

// This thing is mercifully unnecessary: unnecessary because nothing
// in this file depends upon it, and mercifully so because there are
// at least three different notions in the standard:
//   std::is_copy_constructible
//   std::copy_constructible
//   std::copyable
// and using the name of one as an alias for another is nightmarish.

template<typename T> constexpr bool copyable()
{
    return std::is_copy_constructible_v<T>;
}

template<typename T> concept well_move_assignable =
       std::is_move_assignable_v<T>
    && equiplausibly_assignable<T>
    ;

template<typename T> concept well_move_constructible =
       std::is_move_constructible_v<T>
    && equiplausibly_constructible<T>
    ;

struct can_move
{
};

can_move moveable_instance;

struct no_can_move
{
    no_can_move()  = default;
    ~no_can_move() = default;
    no_can_move(no_can_move const&)            = default;
    no_can_move(no_can_move&&)                 = delete;
    no_can_move& operator=(no_can_move const&) = default;
    no_can_move& operator=(no_can_move&&)      = delete;
};

/// Classes for unit testing.
///
/// Class names are generally one capital letter and four digits,
/// signifying {cctor, mctor, cassign, massign}:
///   0 = user declared as defaulted
///   1 = not user declared
///   2 = explicitly defaulted, but inaccessible
///   3 = explicitly deleted
///   4 = explicitly defaulted, but implicitly deleted [move only]

struct A0000
{
    A0000()  = default;
    ~A0000() = default;
    A0000(A0000 const&)            = default;
    A0000(A0000&&)                 = default;
    A0000& operator=(A0000 const&) = default;
    A0000& operator=(A0000&&)      = default;
};

struct A0101
{
    A0101()  = default;
    ~A0101() = default;
    A0101(A0101 const&)            = default;
//  A0101(A0101&&)                 // not declared
    A0101& operator=(A0101 const&) = default;
//  A0101& operator=(A0101&&)      // not declared
};

struct A0202
{
    A0202()  = default;
    ~A0202() = default;
    A0202(A0202 const&)            = default;
    A0202& operator=(A0202 const&) = default;
  protected:
    A0202(A0202&&)                 = default;
    A0202& operator=(A0202&&)      = default;
};

struct A0303
{
    A0303()  = default;
    ~A0303() = default;
    A0303(A0303 const&)            = default;
    A0303(A0303&&)                 = delete;
    A0303& operator=(A0303 const&) = default;
    A0303& operator=(A0303&&)      = delete;
};

#if defined LMI_CLANG
#   pragma clang diagnostic push
#   pragma clang diagnostic ignored "-Wdefaulted-function-deleted"
#endif // defined LMI_CLANG
struct A0404 : public no_can_move
{
    A0404()  = default;
    ~A0404() = default;
    A0404(A0404 const&)            = default;
    A0404(A0404&&)                 = default;
    A0404& operator=(A0404 const&) = default;
    A0404& operator=(A0404&&)      = default;
};

struct A0505
{
    A0505()  = default;
    ~A0505() = default;
    A0505(A0505 const&)            = default;
    A0505(A0505&&)                 = default;
    A0505& operator=(A0505 const&) = default;
    A0505& operator=(A0505&&)      = default;
//  int const i_ {}; // inhibits assignment, not construction.
    can_move& cm_ {moveable_instance};
};
#if defined LMI_CLANG
#   pragma clang diagnostic pop
#endif // defined LMI_CLANG

struct A3030
{
    A3030()  = default;
    ~A3030() = default;
    A3030(A3030 const&)            = delete;
    A3030(A3030&&)                 = default;
    A3030& operator=(A3030 const&) = delete;
    A3030& operator=(A3030&&)      = default;
};

void test_classes()
{
//   0 = user declared as defaulted
//   1 = not user declared
//   2 = explicitly defaulted, but inaccessible
//   3 = explicitly deleted
//   4 = unmoveable due to base
//   5 = unmoveable due to const member
//
// Hypotheses:
//   r ≡ t
//   x ≡ q ∧ r
//   y ≡ s ∧ t
//   z ≡ q
//
// 0000 0101 0202 0303 0404 0505 3030
//   +    +    +    +    +    +    -   p: is_copy_constructible
//   +    +    -    -    +    +    +   q: is_move_constructible
//   +    -    +    +    -    +    +   r: equiplausibly_constructible
//   +    +    -    -    +    -    +   s: is_move_assignable
//   +    -    +    +    -    +    +   t: equiplausibly_assignable
//   +    -    -    -    -    +    +   x: move construct has move semantics
//   +    -    -    -    -    -    +   y: move assign has move semantics
//   +    +    -    -    +    +    +   z: move compiles without error

    static_assert( std::is_copy_constructible_v<A0000>);
    static_assert( std::is_move_constructible_v<A0000>);
    static_assert(!std::is_constructible_v<A0000,ambiguator<A0000>>);
    static_assert( copyable<A0000>());
    static_assert( well_move_constructible<A0000>);
    static_assert( well_move_assignable<A0000>);

    static_assert( std::is_copy_constructible_v<A0000>);
    static_assert( std::is_copy_constructible_v<A0101>);
    static_assert( std::is_copy_constructible_v<A0202>);
    static_assert( std::is_copy_constructible_v<A0303>);
    static_assert( std::is_copy_constructible_v<A0404>);
    static_assert( std::is_copy_constructible_v<A0505>);
    static_assert(!std::is_copy_constructible_v<A3030>);

    static_assert( std::is_move_constructible_v<A0000>);
    static_assert( std::is_move_constructible_v<A0101>);
    static_assert(!std::is_move_constructible_v<A0202>);
    static_assert(!std::is_move_constructible_v<A0303>);
    static_assert( std::is_move_constructible_v<A0404>);
    static_assert( std::is_move_constructible_v<A0505>);
    static_assert( std::is_move_constructible_v<A3030>);

    static_assert( std::is_move_assignable_v<A0000>);
    static_assert( std::is_move_assignable_v<A0101>);
    static_assert(!std::is_move_assignable_v<A0202>);
    static_assert(!std::is_move_assignable_v<A0303>);
    static_assert( std::is_move_assignable_v<A0404>);
    static_assert(!std::is_move_assignable_v<A0505>);
    static_assert( std::is_move_assignable_v<A3030>);

    static_assert(!std::is_constructible_v<A0000,ambiguator<A0000>>);
    static_assert( std::is_constructible_v<A0101,ambiguator<A0101>>);
    static_assert(!std::is_constructible_v<A0202,ambiguator<A0202>>);
    static_assert(!std::is_constructible_v<A0303,ambiguator<A0303>>);
    static_assert( std::is_constructible_v<A0404,ambiguator<A0404>>);
    static_assert(!std::is_constructible_v<A0505,ambiguator<A0505>>);
    static_assert(!std::is_constructible_v<A3030,ambiguator<A3030>>);

    static_assert( equiplausibly_constructible<A0000>);
    static_assert(!equiplausibly_constructible<A0101>);
    static_assert( equiplausibly_constructible<A0202>);
    static_assert( equiplausibly_constructible<A0303>);
    static_assert(!equiplausibly_constructible<A0404>);
    static_assert( equiplausibly_constructible<A0505>);
    static_assert( equiplausibly_constructible<A3030>);

    static_assert( equiplausibly_assignable<A0000>);
    static_assert(!equiplausibly_assignable<A0101>);
    static_assert( equiplausibly_assignable<A0202>);
    static_assert( equiplausibly_assignable<A0303>);
    static_assert(!equiplausibly_assignable<A0404>);
    static_assert( equiplausibly_assignable<A0505>);
    static_assert( equiplausibly_assignable<A3030>);

    static_assert( copyable<A0000>());
    static_assert( copyable<A0101>());
    static_assert( copyable<A0202>());
    static_assert( copyable<A0303>());
    static_assert( copyable<A0404>());
    static_assert( copyable<A0505>());
    static_assert(!copyable<A3030>());

    static_assert( well_move_constructible<A0000>);
    static_assert(!well_move_constructible<A0101>);
    static_assert(!well_move_constructible<A0202>);
    static_assert(!well_move_constructible<A0303>);
    static_assert(!well_move_constructible<A0404>);
    static_assert( well_move_constructible<A0505>); // but not move-assignable
    static_assert( well_move_constructible<A3030>);

    static_assert( well_move_assignable<A0000>);
    static_assert(!well_move_assignable<A0101>);
    static_assert(!well_move_assignable<A0202>);
    static_assert(!well_move_assignable<A0303>);
    static_assert(!well_move_assignable<A0404>);
    static_assert(!well_move_assignable<A0505>); // move-constructible, however
    static_assert( well_move_assignable<A3030>);

    A0000 a0000 {};
    A0101 a0101 {};
    A0202 a0202 {};
    A0303 a0303 {};
    A0404 a0404 {};
    A0505 a0505 {};
    A3030 a3030 {};

    A0000 b0000 {std::move(a0000)};
    A0101 b0101 {std::move(a0101)};
//  A0202 b0202 {std::move(a0202)}; // protected
//  A0303 b0303 {std::move(a0303)}; // deleted
    A0404 b0404 {std::move(a0404)};
    A0505 b0505 {std::move(a0505)};
    A3030 b3030 {std::move(a3030)};

    A0000 c0000; c0000 = std::move(a0000);
    A0101 c0101; c0101 = std::move(a0101);
//  A0202 c0202; c0202 = std::move(a0202); // protected
//  A0303 c0303; c0303 = std::move(a0303); // deleted
    A0404 c0404; c0404 = std::move(a0404);
//  A0505 c0505; c0505 = std::move(a0505); // copy= and move= implicitly deleted
    A3030 c3030; c3030 = std::move(a3030);

    stifle_unused_warning(a0202);
    stifle_unused_warning(a0303);

    stifle_unused_warning(b0000);
    stifle_unused_warning(b0101);
//  stifle_unused_warning(b0202);
//  stifle_unused_warning(b0303);
    stifle_unused_warning(b0404);
    stifle_unused_warning(b0505);
    stifle_unused_warning(b3030);
}

int test_main(int, char*[])
{
    test_classes();

    return 0;
}
