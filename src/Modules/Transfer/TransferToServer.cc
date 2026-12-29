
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


#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>

#include "TransferToServer.hh"
#include "ServerKeys.hh"
#include "../../Control/MainControl.hh"
#include "../../Control/ModulesConf.hh"
#include "../../CommonData/CmplSourceInput.hh"
#include "../../CommonData/ExternDataInfo.hh"
#include "../../CommonData/Solution.hh"
#include "../../Extensions/DataImport/XlsDataFiles.hh"


namespace cmpl
{
	/*********** module definition **********/

	// defines the module "transferToServer" that is implemented in class "TransferToServer".
	// to register this module you have to insert "MODULE_CLASS_REG(<execution step>, transferToServer, <description>)" to file "modules.reg"
	MODULE_CLASS( transferToServer, TransferToServer )

	// a request for the results is answered at the latest after this time (seconds), new output comes at once
	#define SERVER_WAIT			15

	// give up if the server does not answer for this time (seconds), it cancels problems after a similar time without requests
	#define SERVER_MAX_PAUSE	120


	/*********** initialization **********/

	/**
	 * initialize modul, to call immediately after the constructor.
	 * @param ctrl			main object
	 * @param data			data object
	 * @param name			module name (or alias)
	 */
	void TransferToServer::init(MainControl *ctrl, MainData *data, const char *name)
	{
		ModuleBase::init(ctrl, data, name);

		_urlSrc = -1;
		_onServer = false;
		_onServerSrc = -1;
		_solutionPool = false;
	}


	/*********** handling of command line options **********/

#define OPTION_SERVER_URL		10
#define OPTION_FILEALIAS		11
#define OPTION_DISPLAY			12
#define OPTION_ON_SERVER		13

	/**
	 * register command line options options for delivery to this module
	 * @param modOptReg		vector to register in
	 */
	void TransferToServer::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
	{
		ModuleBase::regModOptions(modOptReg);

		REG_CMDL_OPTION( OPTION_SERVER_URL, "url", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );
		REG_CMDL_OPTION( OPTION_ON_SERVER, "onServer", 0, 0, CMDL_OPTION_NEG_DELIV, true );
		REG_CMDL_OPTION( OPTION_FILEALIAS, "filealias", 0, -1, CMDL_OPTION_NEG_ERROR, false );
		REG_CMDL_OPTION( OPTION_DISPLAY, "display", 1, 200, CMDL_OPTION_NEG_NO_ARG, false );
	}

	/**
	 * parse single option from command line options, this function is called for every delivered option
	 * @param ref			reference number of option registration, should be used for discriminate the options
	 * @param prio			priority value of option
	 * @param opt			option
	 * @return				true if option is used by the module
	 */
	bool TransferToServer::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
	{
		if (ModuleBase::parseOption(ref, prio, opt))
			return true;

		switch (ref) {
			case OPTION_SERVER_URL:
				// with "-no-url" the local execution can be forced for a cmpl file with an url in its header
				_url = (opt->neg() ? string() : (*opt)[0]);
				_urlSrc = (prio >> 12) & 0xF;
				_urlLoc = opt->loc(true);
				return true;

			case OPTION_ON_SERVER:
				_onServer = !opt->neg();
				_onServerSrc = (prio >> 12) & 0xF;
				_onServerLoc = opt->loc(true);
				return true;

			case OPTION_FILEALIAS:
				parseFileAliases(opt, _fileAlias, _fileAliasPrio);
				return true;

			case OPTION_DISPLAY:
				for (size_t i = 0; i < opt->size(); i++) {
					if (StringStore::lrTrim(StringStore::upperCase((*opt)[i])) == "SOLUTIONPOOL")
						_solutionPool = true;
				}
				return false;	// the option belongs to the solution reports
		}

		return false;
	}

	/**
	 * writes usage info for the module to stream
	 * @param s				stream to write to
	 */
	void TransferToServer::usage(ostream& s)
	{
		ModuleBase::usage(s);

		s << "  -onServer                     solve the problem on the default cmpl server, see -save-key and -default-server" << endl;
		s << "  -url <server-url>             solve the problem on the given cmpl server" << endl;
		s << "                                    API key: environment variable CMPL_API_KEY or stored with -url <server-url> -save-key" << endl;
	}

	/**
	 * run module function
	 */
	void TransferToServer::run()
	{
		_ctrl->errHandler().setExecStep("run");

		PROTO_OUTL("Start run module " << moduleName());

		// an option of the command line goes before one in the cmpl header, and with the same source a given url before the default server
		bool useUrl = (!_url.empty() && (_urlSrc >= _onServerSrc));
		bool useDefault = (!useUrl && _onServer && _onServerSrc >= _urlSrc);
		LocationInfo& loc = (useUrl ? _urlLoc : _onServerLoc);

		if (useUrl || useDefault) {
			// all other modules between precompiler and solution reports run on the server
			int delMod = _ctrl->delModules(MODULE_CONF_ORDER_TO_SERVER + 1, MODULE_CONF_ORDER_SOLUTIONASCII - 1);
			PROTO_OUTL("de-activate " << delMod << " modules on client side");

			string url = (useUrl ? ServerKeys::normUrl(_url) : ServerKeys::defaultServer());
			if (url.empty()) {
				_ctrl->errHandler().error(ERROR_LVL_NORMAL, "there is no default CMPL server for -onServer (store it with: cmpl -url <server-url> -save-key)", loc);
				PROTO_OUTL("End run module " << moduleName());
				return;
			}

			JsonValue problem = getProblem();

			// the key of the environment variable is not bound to a server, therefore a cmpl file must not decide where it is sent to
			string key = ServerKeys::key(url, !(useUrl && _urlSrc == CMDLINE_OPT_PARSE_HEADER));

			try {
				ServerConnection con(url, key);
				CmplOutput(cout, "Solving on CMPL server " + url);

				// ask first, so that the problem is not sent in vain
				checkVersions(con);

				JsonValue res = solve(con, problem);
				insertResults(res, loc);
			}
			catch (ServerException& e) {
				string msg = string("CMPL server: ") + e.what();
				if (e.httpCode() == 401)
					msg += " (set the environment variable CMPL_API_KEY or store the key with: cmpl -url " + url + " -save-key)";
				_ctrl->errHandler().error(ERROR_LVL_NORMAL, msg.c_str(), loc);
				if (e.httpCode() == 422)
					reportVersionDiff(loc);
			}
		}

		PROTO_OUTL("End run module " << moduleName());
	}

	/**
	 * compare two version numbers
	 * @return				< 0: a is older / 0: same or one of them is no version number / > 0: a is newer
	 */
	static int compareVersions(const string& a, const string& b)
	{
		int va[3] = { 0, 0, 0 }, vb[3] = { 0, 0, 0 };
		if (sscanf(a.c_str(), "%d.%d.%d", va, va + 1, va + 2) < 1 || sscanf(b.c_str(), "%d.%d.%d", vb, vb + 1, vb + 2) < 1)
			return 0;

		for (int i = 0; i < 3; i++) {
			if (va[i] != vb[i])
				return va[i] < vb[i] ? -1 : 1;
		}
		return 0;
	}

	/**
	 * check whether this cmpl and the server fit together
	 * @param con			connection to the server; throws ServerException if not
	 */
	void TransferToServer::checkVersions(ServerConnection& con)
	{
		JsonValue info = con.info();
		const string& version = info["cmpl"].str();
		const string& build = info["cmplBuild"].str();
		string server = version + (build.empty() ? string() : " (" + build + ")");

		if (compareVersions(version, CMPL_MIN_SERVER_VERSION) < 0)
			throw ServerException("this server has CMPL " + server + ", but at least CMPL " + CMPL_MIN_SERVER_VERSION
				+ " is needed. The operator of the server has to update it.", 0, false);

		// solution and messages as JSON
		bool json = false;
		for (const JsonValue& f : info["resultFormats"].items())
			json |= (f.str() == "json");
		if (!json)
			throw ServerException("this server (CMPL " + server + ") does not yet return solutions as JSON, as this version of CMPL needs it."
				" The operator of the server has to update it.", 0, false);

		// the server checks this too, a server without this value accepts all versions
		const string& minClient = info["minClientVersions"]["cmpl"].str();
		if (compareVersions(CMPL_VERSION, minClient) < 0)
			throw ServerException("this server needs at least CMPL " + minClient + ", but this is CMPL " + MainControl::versionText()
				+ ". Please update CMPL.", 0, false);

		int cmp = compareVersions(version, CMPL_VERSION);
		if (cmp < 0 || (cmp == 0 && !build.empty() && *MainControl::build() && build != MainControl::build()))
			_versionDiff = "the server has CMPL " + server + ", but this is CMPL " + MainControl::versionText()
				+ ". This can be the cause of the error.";
	}

	/**
	 * after an error on the server: tell that it has another version of cmpl, this can be the cause
	 * @param loc			location of the option for the server
	 */
	void TransferToServer::reportVersionDiff(LocationInfo& loc)
	{
		if (!_versionDiff.empty())
			_ctrl->errHandler().error(ERROR_LVL_WARN, _versionDiff.c_str(), loc);
	}

	/**
	 * get the problem for the server
	 * @return				request
	 */
	JsonValue TransferToServer::getProblem()
	{
		// options which are only relevant for the precompiler or the results here
		static const set<string> clientOpts({ "url", "onServer", "i", "cmpl", "arg", "include", "filealias", "startdefloc", "data", "cdat", "xlsdata", "xdat",
				"o-pre", "o-extern", "p", "e", "cmsg", "cmsg-xml", "silent-start", "trace-scanner",
				"display", "solution", "solution-xml", "solution-digits", "solutionAscii", "solutionCsv", "solutionStdOut", "solStdOut" });

		// name of the model as it is used in messages; the server allows only simple names
		string base = StringStore::modelName(_data->cmplFileBase());
		if (base.empty() || base[0] == '-' || base[0] == '_' || base[0] == '.' || base.find_first_of("=\"{}:") != string::npos)
			base = "model";

		string model = base + ".cmpl";
		string extdata = base + ".extdata";
		string optfile = base + ".optcmpl";

		JsonValue files(JsonValue::object);
		set<string> names({ model, extdata, optfile });

		// cmpl text with position marks, so that the locations in messages are the original ones
		GET_DATA(CmplSourceInput, src);
		files.add(model, src ? src->contents() : string());

		JsonValue options(JsonValue::array);

		// extern data
		GET_DATA(ExternDataInfo, ed);
		if (ed) {
			// the known positions of the values are only valid if the files are the same there
#if defined(_WIN32) || defined(WIN32)
			bool samePos = false;
#else
			bool samePos = true;
#endif

			set<const char *> data;
			ed->getDataFileNames(_data, data);
			for (const char *d : data) {
				if (names.insert(d).second) {
					string text = readDataFile(d);
					samePos = samePos && JsonValue::isUtf8(text);
					files.add(d, text);
				}
			}

			ostringstream ext;
			ed->writeTo(ext, _data, samePos);
			if (!ext.str().empty()) {
				files.add(extdata, ext.str());
				options.add("-i-extern");
				options.add(extdata);
			}
		}

		// options
		ostringstream opts;
		_ctrl->writeServerOptFile(opts, clientOpts, names, _resultFiles);
		if (!opts.str().empty()) {
			files.add(optfile, opts.str());
			options.add("-i-opt");
			options.add(optfile);
		}

		// the complete solution, what of it is shown is decided here
		for (const char *o : { "-silent-start", "-display", "generatedElements" })
			options.add(o);
		if (_solutionPool)
			options.add("solutionPool");

		JsonValue problem(JsonValue::object);
		problem.add("model", model);
		problem.add("files", files);
		problem.add("options", options);
		problem.add("resultFormat", "json");
		return problem;
	}

	/**
	 * read content of a data file, XlsData is converted to cmpl data
	 * @param name			name of the data file
	 * @return				content
	 */
	string TransferToServer::readDataFile(const string& name)
	{
		string text, fn = name;
		LocationInfo loc(PositionInfo(POSITION_TYPE_DESCR, _data->globStrings()->store(name)));

		try {
			FileInput file;
			file.setFile(_data, IO_MODE_FILE, &fn, NULL);
			file.setAliases(&_fileAlias);
			istream *is = file.open();
			text.assign((istreambuf_iterator<char>(*is)), istreambuf_iterator<char>());
			file.close();

			if (XlsDataFiles::isXlsData(text))
				text = XlsDataFiles::instance().cmplData(name, text);
		}
		catch (FileException& e) {
			_ctrl->errHandler().error(ERROR_LVL_FATAL, _ctrl->printBuffer("%s: data file '%s'", e.what(), e.filename().c_str()), loc);
		}
		catch (exception& e) {
			_ctrl->errHandler().error(ERROR_LVL_FATAL, "error in data file", loc, &e);
		}

		return text;
	}

	/**
	 * submit the problem and wait for the results
	 * @param con			connection to the server
	 * @param problem		problem for the server
	 * @return				results
	 */
	JsonValue TransferToServer::solve(ServerConnection& con, const JsonValue& problem)
	{
		// not breakable, because without the id the problem could not be cancelled
		JsonValue res = con.request("/v1/solve", &problem, 600, false);
		string id = res["id"].str();

		JsonValue query(JsonValue::object);
		query.add("id", id);

		double offset = 0;
		bool waiting = false;
		int pause = 0;
		chrono::steady_clock::time_point last = chrono::steady_clock::now();

		while (!con.interrupted()) {
			JsonValue q = query;
			q.add("outputOffset", offset);
			q.add("wait", SERVER_WAIT);

			try {
				res = con.request("/v1/results", &q, SERVER_WAIT + 60, true);
			}
			catch (ServerException& e) {
				if (con.interrupted())
					break;

				// the problem is still on the server if only the connection is interrupted
				if (!e.retry() || chrono::steady_clock::now() - last > chrono::seconds(SERVER_MAX_PAUSE))
					throw;
				pause = min(pause + 1, 10);
				con.wait(pause * 1000);
				continue;
			}

			last = chrono::steady_clock::now();
			pause = 0;
			offset = res["outputOffset"].num();
			writeOutput(res["output"].str());

			const string& status = res["status"].str();
			if (status == "waiting") {
				if (!waiting)
					CmplOutput(cout, "Waiting for a free place on the server");
				waiting = true;
			}
			else if (status != "running")
				return res;
		}

		// the destructor of the connection ends the process
		try {
			con.request("/v1/cancel", &query, 5, false);
			CmplOutput(cout, "The problem on the server has been cancelled");
			cout << flush;
		}
		catch (ServerException&) { }
		throw ServerException("interrupted", 0, false);
	}

	/**
	 * output of cmpl and the solver on the server
	 * @param text			output, complete lines
	 */
	void TransferToServer::writeOutput(const string& text)
	{
		size_t p = 0;
		while (p < text.size()) {
			size_t e = text.find('\n', p);
			e = (e == string::npos ? text.size() : e + 1);
			string line = text.substr(p, e - p);
			p = e;

			if (line.compare(0, 5, "CMPL:") == 0) {
				// this message also comes from here
				if (line.compare(0, 23, "CMPL: Cmpl has finished") == 0)
					continue;

				// names of result files
				size_t f = line.rfind(" > ");
				if (f != string::npos) {
					map<string,string>::iterator it = _resultFiles.find(StringStore::lrTrim(line.substr(f + 3)));
					if (it != _resultFiles.end()) {
						FileOutput file;
						file.setData(_data);
						line = line.substr(0, f + 3) + file.fileNameReplaced(it->second) + "\n";
					}
				}
			}

			// warnings about data files can come from the precompiler and again from the server
			size_t m = line.find("): ");
			if (line.compare(0, 9, "warning (") == 0 && m != string::npos && _ctrl->errHandler().isReported(StringStore::lrTrim(line.substr(m + 3))))
				continue;

			cout << line;
		}
		cout << flush;
	}

	/**
	 * insert the results of the server in the local data and write result files
	 * @param res			results
	 * @param loc			location of the option for the server
	 */
	void TransferToServer::insertResults(const JsonValue& res, LocationInfo& loc)
	{
		// messages, also part of the output already written
		bool hasError = false, hasFatal = false;
		for (const JsonValue& m : res["messages"]["messages"].items()) {
			bool warn = (m["type"].str() == "warning");
			if (!warn || !_ctrl->errHandler().isReported(m["text"].str() + "; at " + m["locationText"].str()))
				_ctrl->errHandler().serverMessage(m);
			hasError |= !warn;
			hasFatal |= (m["type"].str() == "fatal");
		}

		// other errors, e.g. limits of the server or a fatal error of cmpl
		const string& status = res["status"].str();
		if (hasError || (status == "error" && res["reason"].str() == "cmpl"))
			reportVersionDiff(loc);
		if (hasFatal || (status == "error" && !hasError && res["reason"].str() == "cmpl")) {
			// fatal error of cmpl, the output of the server already contains the message
			throw FatalException(100, moduleName(), "run");
		}
		if ((status == "error" || status == "cancelled") && !hasError)
			throw ServerException(res["message"].str(), 0, false);

		// written files, only those requested here
		const JsonValue& files = res["files"];
		for (size_t i = 0; i < files.keys().size(); i++) {
			map<string,string>::iterator it = _resultFiles.find(files.keys()[i]);
			if (it == _resultFiles.end())
				continue;

			FileOutput file;
			file.setFile(_data, IO_MODE_FILE, &(it->second), NULL);
			try {
				ostream *os = file.open();
				*os << files.items()[i].str();
				bool ok = !os->flush().fail();
				file.close();
				if (!ok)
					throw FileException("file error: cannot write file", file.fileNameReplaced().c_str());
			}
			catch (FileException& e) {
				LocationInfo loc(PositionInfo(POSITION_TYPE_DESCR, _data->globStrings()->store(e.filename())));
				_ctrl->errHandler().error(ERROR_LVL_NORMAL, e.what(), loc);
			}
		}

		// solution, the solution reports use it
		const JsonValue& solution = res["solution"];
		if (!solution.isNull() && !hasError) {
			SET_NEW_DATA(Solution, sol);
			try {
				sol->readFromJson(solution);
			}
			catch (runtime_error& e) {
				throw ServerException(e.what(), 0, false);
			}
			sol->setProblemName(StringStore::modelName(_data->cmplFileBase()) + ".cmpl");
		}
	}
}
