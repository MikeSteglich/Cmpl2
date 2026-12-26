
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


#include <cstring>
#include <sstream>
#include <iterator>
#include "ExternXlsDataFile.hh"
#include "XlsDataFiles.hh"


namespace cmpl
{
    /**
     * get stream with cmpl data: reads the Excel file given in the CmplXlsData file
     * @param inStr         stream of the opened CmplXlsData file
     * @param fn            name of CmplXlsData file
     * @param conv          object for the converted stream
     * @return              stream with cmpl data
     */
    istream *ExternXlsDataFile::dataStream(istream *inStr, const string& fn, unique_ptr<istream>& conv)
    {
        string text((istreambuf_iterator<char>(*inStr)), istreambuf_iterator<char>());
        string cdat = (XlsDataFiles::isXlsData(text) ? XlsDataFiles::instance().cmplData(fn, text) : text);
        conv.reset(new istringstream(cdat));
        return conv.get();
    }

    /**
     * read all symbols from a data file
     * @param fh                file handling object
     * @param inStr             stream for reading data file
     * @param fn                name of data file
     * @param nm                namespace name / -1: no namespace
     * @param loc				location of data header line
     */
    void ExternXlsDataFile::readFileAllSymbols(ExternDataFileHandleOpt *fh, istream *inStr, string& fn, int nm, LocationInfo& loc)
    {
        string sep = StringStore::whiteSpaces() + "[<";
        string l, s;
        streampos p;
        size_t i;

        // cmpl data, made of the Excel file or passed by pyCmpl
        string text((istreambuf_iterator<char>(*inStr)), istreambuf_iterator<char>());
        istringstream txtStr(text);
        inStr = &txtStr;
        if ((text.empty() || text[0] != '@') && text.find("\n@") == string::npos) {
            ExternDataFile::readFileAllSymbols(fh, inStr, fn, nm, loc);
            return;
        }

        const char *inpstart = "@input";
        bool inpsect = false;

        while (getline(*inStr, l)) {
            if (!l.empty() && (l[0] == '%' || l[0] == '@')) {
                i = l.find_first_of(sep);

                if (l[0] == '@') {
                    inpsect = ((i == string::npos && l == inpstart) || (i == strlen(inpstart) && l.substr(0, i) == inpstart));
                }

                else if (inpsect) {
                    p = inStr->tellg() - (streamoff)(inStr->gcount());

                    s = (i != string::npos ? l.substr(1, i - 1) : l.substr(1));
                    s = StringStore::lTrim(s);

                    insertDataSymbol(fh, nm, s, fn, loc, (long)p);
                }
            }
        }
    }
}


