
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

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <sys/stat.h>

#include "XlsDataFiles.hh"

#ifdef CMPL_XLSDATA
#include "../../XlsData/xlsdata.h"
#endif

namespace cmpl
{
    static bool exists(const string& name)
    {
        return ifstream(name.c_str()).good();
    }

    static size_t nameStart(const string& path)
    {
#ifdef _WIN32
        size_t p = path.find_last_of("/\\:");
#else
        size_t p = path.find_last_of('/');
#endif
        return (p == string::npos ? 0 : p + 1);
    }

    static string fullName(const string& name)
    {
#ifdef _WIN32
        char *p = _fullpath(NULL, name.c_str(), 0);
#else
        char *p = realpath(name.c_str(), NULL);
#endif
        string res = (p ? p : name);
        free(p);
        return res;
    }

    static string readAll(const string& name)
    {
        ifstream s(name.c_str(), ios::binary);
        string res((istreambuf_iterator<char>(s)), istreambuf_iterator<char>());
        if (!s.is_open() || s.bad())
            throw runtime_error("Excel file '" + name + "' cannot be read");
        return res;
    }

#ifdef CMPL_XLSDATA
    /**
     * get result of a library function without its first line / throw its error
     */
    static string result(char *res, const string& name)
    {
        string r = (res ? res : "ERROR\t0\tout of memory\n");
        xd_free(res);
        if (r.compare(0, 3, "OK\n") == 0)
            return r.substr(3);

        // ERROR <line> <message>
        size_t p = r.find('\t'), q = r.find('\t', p + 1);
        string line = r.substr(p + 1, q - p - 1), msg = r.substr(q + 1, r.find('\n') - q - 1);
        throw runtime_error("'" + name + "'" + (line == "0" ? "" : " line " + line) + ": " + msg);
    }
#endif

    XlsDataFiles& XlsDataFiles::instance()
    {
        static XlsDataFiles files;
        return files;
    }

    bool XlsDataFiles::isXlsData(const string& text)
    {
        istringstream s(text);
        string l;
        bool first = true;
        while (getline(s, l)) {
            size_t p = l.find_first_not_of(" \t\r");
            if (p == string::npos || l[p] == '#')
                continue;
            if (l.compare(p, 7, "@source") == 0)
                return true;

            // without @ only as first line, because in cmpl data such a line can be a value
            string w = l.substr(p, l.find_last_not_of(" \t\r") - p + 1);
            if (first && (w == "source" || w == "input" || w == "output"))
                return true;
            first = false;
        }
        return false;
    }

    string XlsDataFiles::cmplData(const string& name, const string& text)
    {
        lock_guard<mutex> lock(_mtx);
        if (_files.count(name))
            return _files[name].cdat;

#ifdef CMPL_XLSDATA
        File f;
        f.xdat = text;
        f.output = false;

        string file;
        istringstream plan(result(xd_plan(text.c_str()), name));
        string l;
        while (getline(plan, l)) {
            if (l.compare(0, 5, "FILE\t") == 0)
                file = l.substr(5);
            else if (l.compare(0, 4, "OUT\t") == 0)
                f.output = true;
        }

        // relative to the CmplXlsData file, or to the working directory if it is only found there
        string path = name.substr(0, nameStart(name)) + file;
        if (!exists(path))
            path = file;
        if (!exists(path))
            throw runtime_error("'" + name + "': Excel file '" + file + "' not found");
        f.xlsx = fullName(path);

        string xlsx = readAll(f.xlsx);
        f.cells = result(xd_read(text.c_str(), (const unsigned char *)xlsx.data(), (int)xlsx.size()), name);
        f.cdat = result(xd_cmpldata(text.c_str(), f.cells.c_str()), name);

        _files[name] = f;
        return f.cdat;
#else
        throw runtime_error("'" + name + "': this cmpl was built without support for Excel files");
#endif
    }

    map<string, string> XlsDataFiles::outputs()
    {
        lock_guard<mutex> lock(_mtx);
        map<string, string> res;
        for (auto& f : _files) {
            if (f.second.output)
                res[f.first] = f.second.xlsx;
        }
        return res;
    }

    void XlsDataFiles::write(const string& name, const string& solution)
    {
        lock_guard<mutex> lock(_mtx);
        File& f = _files.at(name);

#ifdef CMPL_XLSDATA
        // Excel would not notice the change, and overwrite it with its next saving
        size_t p = nameStart(f.xlsx);
        string lock1 = f.xlsx.substr(0, p) + "~$" + f.xlsx.substr(p);
        if (exists(lock1))
            throw runtime_error("the file is open in Excel, please close it there and solve again (if it is not open, delete '" + lock1 + "')");

        string cells = result(xd_solution(f.xdat.c_str(), f.cells.c_str(), solution.c_str()), name);

        // the file as it is now, it can be changed since reading
        string old = readAll(f.xlsx);
        char *data = NULL;
        int size = 0;
        result(xd_write((const unsigned char *)old.data(), (int)old.size(), cells.c_str(), &data, &size), name);

        // the old file stays until the new one is complete
        string tmp = f.xlsx + ".cmpl-tmp";
        ofstream o(tmp.c_str(), ios::binary | ios::trunc);
        o.write(data, size);
        o.close();
        xd_free(data);
        bool ok = o.good();
        if (ok) {
#ifdef _WIN32
            // fails if another program has opened the file
            ok = (remove(f.xlsx.c_str()) == 0);
#else
            struct stat st;
            if (stat(f.xlsx.c_str(), &st) == 0)
                chmod(tmp.c_str(), st.st_mode & 07777);
#endif
            ok = (ok && rename(tmp.c_str(), f.xlsx.c_str()) == 0);
        }
        if (!ok) {
            remove(tmp.c_str());
            throw runtime_error("the file cannot be written, perhaps it is open in another program");
        }
#endif
    }
}
