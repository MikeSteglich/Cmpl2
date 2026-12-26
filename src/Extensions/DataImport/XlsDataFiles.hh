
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

#ifndef XLSDATAFILES_HH
#define XLSDATAFILES_HH

#include <map>
#include <mutex>
#include <string>

using namespace std;

namespace cmpl
{
    /**
     * the <code>XlsDataFiles</code> class holds the CmplXlsData files of the model: they are read when their data are imported,
     * and needed again after the optimization for writing the solution to the Excel file.
     * The Excel file itself is handled in the library XlsData, that is used by Cmpl Studio too.
     */
    class XlsDataFiles
    {
    private:
        struct File {
            string xdat;            ///< content of the CmplXlsData file
            string xlsx;            ///< full name of the Excel file
            string cells;           ///< cells read for the input section
            string cdat;            ///< cmpl data made of them
            bool output;            ///< there is an output section
        };

        mutex _mtx;
        map<string, File> _files;   ///< key is the name of the CmplXlsData file

        XlsDataFiles()      { }

    public:
        static XlsDataFiles& instance();

        /**
         * check whether the content is CmplXlsData with an Excel file as source, otherwise it contains the values itself
         */
        static bool isXlsData(const string& text);

        /**
         * read the Excel file, only for the first call for this name
         * @param name      name of the CmplXlsData file
         * @param text      content of the CmplXlsData file
         * @return          cmpl data
         * @throws          runtime_error
         */
        string cmplData(const string& name, const string& text);

        /**
         * get names of the CmplXlsData files with an output section, together with the name of their Excel file
         */
        map<string, string> outputs();

        /**
         * write the solution to the Excel file
         * @param name      name of the CmplXlsData file
         * @param solution  solution as CmplSolutions document
         * @throws          runtime_error
         */
        void write(const string& name, const string& solution);
    };
}

#endif // XLSDATAFILES_HH
