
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


#ifndef TRANSFERTOSERVER_HH
#define TRANSFERTOSERVER_HH

#include <map>
#include <string>

#include "ServerConnection.hh"
#include "../../Control/ModuleBase.hh"

using namespace std;



namespace cmpl
{
    /**
	 * <code>TransferToServer</code> solves the problem on a cmpl server if it is demanded by -onServer (default server of the user) or -url.
	 *
	 * The precompiled cmpl text (with it all included files), the info about extern data, the data files and the
	 * options are sent to the server. The modules for parsing, execution, model output and solvers don't run here.
	 * The solution and the messages of the server are inserted in the local data, so that all solution reports,
	 * the message file and Excel files are written in the same way as with a local execution.
	 */
	class TransferToServer : public ModuleBase
	{

		/************** command line options **********/

	private:
		string _url;							///< url of the cmpl server (option -url) / empty: not given or negated
		int _urlSrc;							///< source of the option -url (CMDLINE_OPT_PARSE_...) / -1: not given
		LocationInfo _urlLoc;					///< location of the option -url (for error messages only)

		bool _onServer;							///< use the default server (option -onServer)
		int _onServerSrc;						///< source of the option -onServer (CMDLINE_OPT_PARSE_...) / -1: not given
		LocationInfo _onServerLoc;				///< location of the option -onServer (for error messages only)

		map<string,string> _fileAlias;			///< aliases for data file names
		map<string,unsigned> _fileAliasPrio;	///< priorities for entries in _fileAlias
		bool _solutionPool;						///< all solutions are wanted (option -display solutionPool)

		string _versionDiff;					///< older or other version of cmpl on the server / empty: same or newer

		map<string,string> _resultFiles;		///< files written by the server: file name on the server -> file name here


		/************** overwritten methods of <code>ModuleBase</code> **********/

	public:
		/**
		 * initialize modul, to call immediately after the constructor.
		 * @param ctrl			main object
		 * @param data			data object
		 * @param name			module name (or alias)
		 */
		virtual void init(MainControl *ctrl, MainData *data, const char *name);

		/**
		 * run module function
		 */
		virtual void run();

	protected:
		/**
		 * register command line options options for delivery to this module
		 * @param modOptReg		vector to register in
		 */
		virtual void regModOptions(vector<CmdLineOptList::RegOption> &modOptReg);

		/**
		 * parse single option from command line options, this function is called for every delivered option
		 * @param ref			reference number of option registration, should be used for discriminate the options
		 * @param prio			priority value of option
		 * @param opt			option
		 * @return				true if option is used by the module
		 */
		virtual bool parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt);

		/**
		 * writes usage info for the module to stream
		 * @param s				stream to write to
		 */
		virtual void usage(ostream& s);


		/************** module functionality **********/

	private:
		/**
		 * get the problem for the server
		 * @return				request
		 */
		JsonValue getProblem();

		/**
		 * read content of a data file, XlsData is converted to cmpl data
		 * @param name			name of the data file
		 * @return				content
		 */
		string readDataFile(const string& name);

		/**
		 * check whether this cmpl and the server fit together
		 * @param con			connection to the server; throws ServerException if not
		 */
		void checkVersions(ServerConnection& con);

		/**
		 * after an error on the server: tell that it has another version of cmpl, this can be the cause
		 * @param loc			location of the option for the server
		 */
		void reportVersionDiff(LocationInfo& loc);

		/**
		 * submit the problem and wait for the results
		 * @param con			connection to the server
		 * @param problem		problem for the server
		 * @return				results
		 */
		JsonValue solve(ServerConnection& con, const JsonValue& problem);

		/**
		 * output of cmpl and the solver on the server
		 * @param text			output, complete lines
		 */
		void writeOutput(const string& text);

		/**
		 * insert the results of the server in the local data and write result files
		 * @param res			results
		 * @param loc			location of the option for the server
		 */
		void insertResults(const JsonValue& res, LocationInfo& loc);
	};
}

#endif // TRANSFERTOSERVER_HH

