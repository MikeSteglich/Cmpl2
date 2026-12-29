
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

#ifndef SOLUTIONJSON_HH
#define SOLUTIONJSON_HH

#include "SolutionReport.hh"
#include "../../Control/FileBase.hh"

namespace cmpl
{
    /**
     * module class for writing the solution as CmplSolution document (JSON)
     */
    class SolutionJson : public SolutionReport
    {
    private:
        FileOutput _file;
        bool _write;                    ///< the document is wanted

    protected:
        int _digits;                    ///< significant digits of the values / 0: exact values

    public:
        /**
         * initialize modul, to call immediately after the constructor.
         * @param ctrl          main object
         * @param data          data object
         * @param name          module name (or alias)
         */
        void init(MainControl *ctrl, MainData *data, const char *name) override;

        /**
         * run module function
         */
        void run() override;

    protected:
        /**
         * register command line options options for delivery to this module
         * @param modOptReg     vector to register in
         */
        void regModOptions(vector<CmdLineOptList::RegOption> &modOptReg) override;

        /**
         * parse single option from command line options, this function is called for every delivered option
         * @param ref           reference number of option registration, should be used for discriminate the options
         * @param prio          priority value of option
         * @param opt           option
         * @return              true if option is used by the module
         */
        bool parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt) override;

        /**
         * writes usage info for the module to stream
         * @param s             stream to write to
         */
        void usage(ostream& s) override;

        /**
         * write the document
         * @param sol           solutions
         * @param ostr          stream to write to
         */
        void writeDocument(Solution *sol, ostream& ostr);

    private:
        void writeElements(Solution *sol, int nr, bool vars, ostream& ostr);
    };
}

#endif // SOLUTIONJSON_HH
