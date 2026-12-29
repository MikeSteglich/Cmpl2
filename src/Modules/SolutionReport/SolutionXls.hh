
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

#ifndef SOLUTIONXLS_HH
#define SOLUTIONXLS_HH

#include "SolutionJson.hh"

namespace cmpl
{
    /**
     * module class for writing the solution to the Excel files of the CmplXlsData
     */
    class SolutionXls : public SolutionJson
    {
    public:
        /**
         * run module function
         */
        void run() override;

    protected:
        /**
         * register command line options for delivery to this module: only the common ones,
         * the display options do not apply to the cells
         * @param modOptReg     vector to register in
         */
        void regModOptions(vector<CmdLineOptList::RegOption> &modOptReg) override     { ModuleBase::regModOptions(modOptReg); }

        /**
         * writes usage info for the module to stream
         * @param s             stream to write to
         */
        void usage(ostream& s) override                                               { ModuleBase::usage(s); }
    };
}

#endif // SOLUTIONXLS_HH
