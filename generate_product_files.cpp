// Generate product rule and rate files.
//
// Copyright (C) 2003, 2004, 2005, 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018, 2019 Gregory W. Chicares.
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

#include "dbdict.hpp"
#include "fund_data.hpp"
#include "main_common.hpp"
#include "path_utility.hpp"             // initialize_filesystem()
#include "product_data.hpp"
#include "rounding_rules.hpp"
#include "stratified_charges.hpp"

#include <iostream>
#include <ostream>

// Experimental:
#include "data_directory.hpp"
#include "dbnames.hpp"

class E0 : public DBDictionary { public: void specify() override; };
class E1 : public E0           { public: void specify() override; };

void E0::specify()
{
    Add(database_entity(DB_GuarMonthlyPolFee   , 7.65));
    Add(database_entity(DB_CurrMonthlyPolFee   , 4.32));
}

void E1::specify()
{
    // Calling this is crucial, but unfortunately possible to forget:
    E0::specify();
    // Perhaps it should be a ctor instead?

//  Add(database_entity(DB_CurrMonthlyPolFee   , 4.32));
    Add({DB_CurrMonthlyPolFee   , 4.32, "Four thirty-two."});

    // Forbid substandard table ratings with simplified or guaranteed issue.
    int dim_uw_basis[e_number_of_axes] = {1, 1, 1, 1, 5, 1, 1};
    //                              med  para nonmed   SI     GI
    double allow_substd_table[] = {true, true, true, false, false};
    Add({DB_AllowSubstdTable, e_number_of_axes, dim_uw_basis, allow_substd_table});
// Also try one with a gloss...
    Add({DB_AllowSubstdTable, e_number_of_axes, dim_uw_basis, allow_substd_table, "Gloss..."});
}

class F0 : public DBDictionary { public: F0(); };
class F1 : public F0           { public: F1(); };

F0::F0()
{
    Add(database_entity(DB_GuarMonthlyPolFee   , 7.65));
    Add(database_entity(DB_CurrMonthlyPolFee   , 4.32));
}

F1::F1()
{
//  F0::F0(); // called implicitly

//  Add(database_entity(DB_CurrMonthlyPolFee   , 4.32));
    Add({DB_CurrMonthlyPolFee   , 4.32, "Four thirty-two."});

    // Forbid substandard table ratings with simplified or guaranteed issue.
    int dim_uw_basis[e_number_of_axes] = {1, 1, 1, 1, 5, 1, 1};
    //                              med  para nonmed   SI     GI
    double allow_substd_table[] = {true, true, true, false, false};
    Add({DB_AllowSubstdTable, e_number_of_axes, dim_uw_basis, allow_substd_table});
// Also try one with a gloss...
    Add({DB_AllowSubstdTable, e_number_of_axes, dim_uw_basis, allow_substd_table, "Gloss..."});
}

// free fn: convenient, but can't use inheritance
void specimen9()
{
    DBDictionary z;
    z.Add(database_entity(DB_GuarMonthlyPolFee   , 7.65));
    z.Add({DB_CurrMonthlyPolFee   , 4.32, "Four thirty-two."});

    // Forbid substandard table ratings with simplified or guaranteed issue.
    int dim_uw_basis[e_number_of_axes] = {1, 1, 1, 1, 5, 1, 1};
    //                              med  para nonmed   SI     GI
    double allow_substd_table[] = {true, true, true, false, false};
    z.Add({DB_AllowSubstdTable, e_number_of_axes, dim_uw_basis, allow_substd_table});
// Also try one with a gloss...
    z.Add({DB_AllowSubstdTable, e_number_of_axes, dim_uw_basis, allow_substd_table, "Yup!"});

    z.WriteDB(AddDataDir("specimen9.database"));
}

int try_main(int, char*[])
{
    initialize_filesystem();

// Experimental:
    specimen9();

    E0 e0;
//  e0.InitDB(); // instead, do this in base-class default ctor
    e0.specify();
    e0.WriteDB(AddDataDir("specimen0.database"));

    E1 e1;
    e1.specify();
    e1.WriteDB(AddDataDir("specimen1.database"));

    F0().WriteDB(AddDataDir("specimen0f.database"));

    F1().WriteDB(AddDataDir("specimen1f.database"));

    std::cout << "Generating product files." << std::endl;

    DBDictionary       ::write_database_files ();
    FundData           ::write_funds_files    ();
    product_data       ::write_policy_files   ();
    rounding_rules     ::write_rounding_files ();
    stratified_charges ::write_strata_files   ();

    DBDictionary       ::write_proprietary_database_files ();
    FundData           ::write_proprietary_funds_files    ();
    product_data       ::write_proprietary_policy_files   ();
    rounding_rules     ::write_proprietary_rounding_files ();
    stratified_charges ::write_proprietary_strata_files   ();

    std::cout << "\nAll product files written.\n" << std::endl;

    return EXIT_SUCCESS;
}
