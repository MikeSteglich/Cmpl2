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


#include "HeaderOpts.hh"
#include "MainControl.hh"
#include "FileBase.hh"
#include "MainData.hh"
#include "StringStore.hh"

#include <climits>
#include <cstdlib>
#include <cstring>
#include <set>

#if defined(_WIN32) || defined(WIN32)
	#include <windows.h>
#else
	#include <sys/stat.h>
	#include <unistd.h>
#endif


namespace cmpl
{
	/// options whose arguments are names of files to write
	static const set<string> writeOpts({ "e", "cmsg", "cmsg-xml", "p", "o", "o-pre", "o-extern", "o-code", "o-opt", "syntax-xml", "writefile", "datafile-to-client",
			"m", "fm", "fms", "nl", "nls", "mps-nl", "mps-nls", "matrix", "solution", "solution-xml", "solutionAscii", "solutionCsv" });

	/**
	 * full path of an existing file or folder, links are resolved
	 * @return			path / empty: does not exist
	 */
	static string realName(const string& name)
	{
#if defined(_WIN32) || defined(WIN32)
		// also resolves links and junctions
		HANDLE h = CreateFileA(name.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
		if (h == INVALID_HANDLE_VALUE)
			return string();
		char buf[4096];
		DWORD n = GetFinalPathNameByHandleA(h, buf, sizeof(buf), 0);
		CloseHandle(h);
		string res(n && n < sizeof(buf) ? string(buf, n) : string());
		for (char& c : res)
			c = tolower((unsigned char)c);
		return res;
#else
		char *p = realpath(name.c_str(), NULL);
		string res(p ? p : "");
		free(p);
		return res;
#endif
	}

	/// whether there is something with this name, also a link to a missing file
	static bool isThere(const string& name)
	{
#if defined(_WIN32) || defined(WIN32)
		return GetFileAttributesA(name.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
		struct stat st;
		return lstat(name.c_str(), &st) == 0;
#endif
	}

#if defined(_WIN32) || defined(WIN32)
	static const char *pathSeps = "/\\";
#else
	static const char *pathSeps = "/";
#endif

	/// folder of a file name, with separator at the end
	static string folderOf(const string& name)
	{
		size_t p = name.find_last_of(pathSeps);
#if defined(_WIN32) || defined(WIN32)
		if (p == string::npos && name.size() > 1 && name[1] == ':')
			p = 1;
#endif
		return (p == string::npos ? string("./") : name.substr(0, p + 1));
	}

	/**
	 * whether a file is in the folder of the model or below
	 * @param name			file name, relative to the working directory
	 * @param base			name of the model without extension
	 */
	static bool inModelFolder(const string& name, const string& base)
	{
		string root = realName(folderOf(base));
		// a file that exists can be a link to another folder
		string file = realName(isThere(name) ? name : folderOf(name));
		if (root.empty() || file.empty())
			return false;

		size_t n = root.size();
		if (strchr("/\\", root[n - 1]))
			return file.compare(0, n, root) == 0;
		return file.compare(0, n, root) == 0 && (file.size() == n || strchr("/\\", file[n]));
	}

	/**
	 * file name within an option for a solver
	 * @param solver		name of the solver
	 * @param arg			argument: key=value, for CBC and GLPK also a word or "key value"
	 * @return				value that is to check / empty: no file name
	 */
	static string solverFile(const string& solver, const string& arg)
	{
		// the keys of these solvers contain /, e.g. limits/gap
		bool pathKeys = (solver == "HIGHS" || solver == "SCIP" || solver == "CPLEX");

		size_t p = arg.find_first_of("= \t");
		string key = (p == string::npos ? (pathKeys ? arg : string()) : arg.substr(0, p));
		string val = StringStore::lrTrim(p == string::npos ? (pathKeys ? string() : arg) : arg.substr(p + 1));
		if (!pathKeys && key.find_first_of("/\\~") != string::npos)
			return arg;
		if (val.size() > 1 && (val[0] == '"' || val[0] == '\'') && val[val.size() - 1] == val[0])
			val = val.substr(1, val.size() - 2);

		// a number, e.g. .02
		char *end = NULL;
		strtod(val.c_str(), &end);
		if (val.empty() || !*end)
			return string();

		string k = StringStore::lowerCase(key);
		if (val.find_first_of("/\\~:") != string::npos || val[0] == '.' || k.find("file") != string::npos)
			return val;
		return string();
	}


	/**
	 * Checks options from the header of a cmpl file, which can come from somebody else: they write files only in the folder of
	 * the model, and they don't send the model to a server. Options that are not allowed are reported and deleted from the list.
	 * @param ctrl			main object
	 * @param opts			command line options
	 */
	void HeaderOpts::check(MainControl *ctrl, CmdLineOptList& opts)
	{
		string base = ctrl->data()->cmplFileBase();
		vector<pair<CmdLineOptList::SingleOption *, string>> wrong;

		int iter = -1, modspec;
		CmdLineOptList::SingleOption *opt;
		while ((opt = opts.iterOptions(NULL, iter, modspec))) {
			if (opt->neg())
				continue;

			if (opt->opt() == "url") {
				wrong.push_back(make_pair(opt, string("option -url is not allowed in the cmpl header, please use it on the command line")));
				continue;
			}

			bool write = (writeOpts.count(opt->opt()) != 0);
			bool solver = (opt->opt() == "opt");
			if (!write && !solver)
				continue;

			for (size_t i = (solver ? 1 : 0); i < opt->size(); i++) {
				string name = (*opt)[i];
				if (solver) {
					name = solverFile(StringStore::lrTrim(StringStore::upperCase((*opt)[0])), name);
				}
				else {
					// standard output, standard error and standard name
					if (name == "1" || name == "2" || name == "-" || name == "--")
						continue;
					FileOutput file;
					file.setData(ctrl->data());
					name = file.fileNameReplaced(name);
				}

				if (!name.empty() && (name[0] == '~' || !inModelFolder(name, base))) {
					wrong.push_back(make_pair(opt, "option -" + opt->opt() + " in the cmpl header can only write files in the folder of the model: '" + (*opt)[i] + "'"));
					break;
				}
			}
		}

		// first delete all of them, because the output of an error can throw an exception
		vector<pair<LocationInfo, string>> errors;
		for (auto& w : wrong) {
			errors.push_back(make_pair(w.first->loc(true), w.second));
			opts.delOption(w.first);
		}
		for (auto& e : errors)
			ctrl->errHandler().error(ERROR_LVL_NORMAL, e.second.c_str(), e.first);
	}
}
