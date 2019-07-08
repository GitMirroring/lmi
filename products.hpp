// Product parameters.
//
// Copyright (C) 1998, 2001, 2002, 2003, 2004, 2005, 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018, 2019 Gregory W. Chicares.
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

#ifndef products_hpp
#define products_hpp

#include "config.hpp"

#include "dbdict.hpp"
#include "product_data.hpp"

class sample : public DBDictionary, public product_data {public: sample();};

class sample2 : public sample {public: sample2();};

class sample2naic  : public sample2 {public: sample2naic ();};
class sample2finra : public sample2 {public: sample2finra();};
class sample2prosp : public sample2 {public: sample2prosp();};
class sample2gpp   : public sample2 {public: sample2gpp  ();};
class sample2ipp   : public sample2 {public: sample2ipp  ();};
class sample2xyz   : public sample2 {public: sample2xyz  ();};

#endif // products_hpp
