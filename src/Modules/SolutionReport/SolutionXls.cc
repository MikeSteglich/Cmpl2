
/***********************************************************************
 *  This code is part of CMPL
 *
 *  Copyright (C) 2007, 2008, 2009, 2010, 2011
 *  Mike Steglich - Technical University of Applied Sciences
 *  Wildau, Germany and Thomas Schleiff - Halle(Saale),
 *  Germany
 *
 *  Coliop3 and CMPL are projects of the Technical University of
 *  Applied Sciences Wildau and the Institute for Operations Research
 *  and Business Management at the Martin Luther University
 *  Halle-Wittenberg.
 *  Please visit the project homepage <www.coliop.org>
 *
 *  CMPL is free software; you can redistribute it and/or modify it
 *  under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  CMPL is distributed in the hope that it will be useful, but WITHOUT
 *  ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 *  or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public
 *  License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, see <http://www.gnu.org/licenses/>.
 *
 ***********************************************************************/

#include <sstream>

#include "SolutionXls.hh"
#include "../../Control/MainControl.hh"
#include "../../Extensions/DataImport/XlsDataFiles.hh"

namespace cmpl
{
    // defines the module "solutionReportXls" that is implemented in class "SolutionXls".
    MODULE_CLASS( solutionReportXls, SolutionXls )

    /**
     * run module function
     */
    void SolutionXls::run()
    {
        _ctrl->errHandler().setExecStep("run");

        map<string, string> files = XlsDataFiles::instance().outputs();
        if (files.empty())
            return;

        GET_DATA(Solution, sol);
        if (!sol)
            return;

        if (sol->nrOfSolutions() == 0) {
            for (auto& f : files)
                CmplOutput(cout, "No solution, Excel file is not changed > " + f.second);
            return;
        }

        // all elements with all decimal places
        _ignoreZeros = _ignoreVars = _ignoreCons = _ignoreGeneratedElements = false;
        ostringstream xml;
        xml.precision(15);
        writeSolReport(sol, xml);

        for (auto& f : files) {
            CmplOutput(cout, "Writing solution to Excel file > " + f.second);
            try {
                XlsDataFiles::instance().write(f.first, xml.str());
            }
            catch (exception& e) {
                LocationInfo loc(PositionInfo(POSITION_TYPE_DESCR, f.second.c_str()));
                _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("solution not written to Excel file: %s", e.what()), loc);
            }
        }
    }
}
