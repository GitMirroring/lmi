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

// Relocate:
#include "data_directory.hpp"
#include "dbnames.hpp"

class specimen_0_db : public DBDictionary
{
  public:
    void CrawlingChaos() override;
};

void specimen_0_db::CrawlingChaos()
{
    DBDictionary::InitDB();
    Add(database_entity(DB_GuarMonthlyPolFee   , 7.65));
    Add(database_entity(DB_CurrMonthlyPolFee   , 4.32));
    WriteDB(AddDataDir("eraseme.database"));
}

class specimen_0a_db : public specimen_0_db
{
  public:
    void CrawlingChaos() override;
};

void specimen_0a_db::CrawlingChaos()
{
    specimen_0_db::CrawlingChaos();
    Add(database_entity(DB_GuarMonthlyPolFee   , 5.67));
    Add(database_entity(DB_CurrMonthlyPolFee   , 2.34));
    WriteDB(AddDataDir("eraseme0.database"));
}

int try_main(int, char*[])
{
    initialize_filesystem();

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

    // Relocate:
    {specimen_0_db  z;  z.CrawlingChaos();}
    {specimen_0a_db z;  z.CrawlingChaos();}

    std::cout << "\nAll product files written.\n" << std::endl;

    return EXIT_SUCCESS;
}
