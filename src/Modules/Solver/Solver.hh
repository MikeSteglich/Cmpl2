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

#ifndef SOLVER_HH
#define SOLVER_HH


#include "../../Control/ModuleBase.hh"
#include "../../Control/TmpDir.hh"
#include "../../CommonData/OptModel.hh"


namespace cmpl
{



#define SOLVER_UNDEFINED 99

#define OPT_FILE_OK 100;
#define OPT_FILE_FAIL 101;

#define SOLVER_OK 102;
#define SOLVER_FAIL 103;


#if defined(_WIN32) || defined(WIN32)
    #define POPEN(f,a) = _popen(f,a)
    #define PCLOSE(f,a) = _popen(p)
#else
    #define POPEN(f,a) = popen(f,a)
    #define PCLOSE(f,a) = popen(p)
#endif



class Solver  : public ModuleBase
{


public:


    /**
     * initialize modul, to call immediately after the constructor.
     * @param ctrl			main object
     * @param data			data object
     * @param name			module name (or alias)
     */
    virtual void init(MainControl *ctrl, MainData *data, const char *name);


public:

    /**
     * @brief Returns true if the solver is implemented
     * @param SolverName    solver to be checked
     * @return
     */
    bool isImplemented(string SolverName);

    /**
     * @brief Returns true if the solver is listed in the Cmpl solver option file and its binary exists, or if it is specified by the user
     * @param ctrl          main object
     * @param data          data object
     * @param solverName    solver to be checked (upper case)
     */
    static bool isAvailable(MainControl *ctrl, MainData *data, const string& solverName);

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


protected:
    //bool _isActive;

    /** binary of a solver */
    struct SolverBin {
        string path;                    ///< full name
        bool user;                      ///< specified in the solver option file of the user
    };

    string _solverModule;

    int _solverPrio;                    ///< priority of the option with the solver name / -1: not specified
    string _solverName;
    map<string,SolverBin> _solverBins;  ///< binaries of all known solvers (names in upper case)
    vector<string> _userFileProblems;   ///< messages about wrong lines in the solver option file of the user
    string _solverBinName;
    //int _solverStatus;

    TmpDir _tmpDir;                     ///< directory for the following files
    string _instanceFileName;
    string _instanceSolName;
    string _instanceCmdName;

    string _optFileName;

    string _objName;
    string _objSense;

    int _addConForUnusedVar;

    struct solverOption {
        string key;
        string value;
    };

    bool _solutionPool;

    vector <solverOption> _solverOpts;

    string _solverThreadsArg;           ///< argument of option -solver-threads / empty: option not specified
    LocationInfo _solverThreadsLoc;     ///< location of option -solver-threads

    string _solverDir;                  ///< Windows: directory in which the solver is started, empty for the current one (see solverFileName)
    vector<string> _solverArgs;         ///< arguments for the program of the solver, which is started without a shell
    bool _solverStdErr;                 ///< read also the error output of the solver

    /**
     * @brief name of a temporary file for the solver, for solvers which under Windows cannot open files if the path contains
     *        other characters than ASCII: then only the name, and the solver is started in the directory of the file
     * @param path      path of the file
     * @return          name for the solver, always the path if it contains only ASCII characters and under other systems
     */
    string solverFileName(const string& path);

    /**
     * @brief adds an option specified by the user to the arguments for the solver
     * @param opt       option, it is split at white spaces outside of quotation marks
     */
    void addSolverArgs(const string& opt);

    bool _integerRelaxation;

    /**
     * @brief reads the Cmpl solver option file and the solver option file of the user
     */
    void readOptFile();

    /**
     * @brief sets the full path to the solver binary and checks whether it can be executed
     */
    void setBinFullName();

    /**
     * @brief writes the generated Mps into the tmp folder (or a file with nonlinear expressions, if the model is general nonlinear)
     */
    void writeInstanceFile(string opts);

    /**
     * @brief solver can solve general nonlinear models
     */
    virtual bool supportsNonLinear() const      { return false; }

    /**
     * @brief general nonlinear models are given to the solver as MPS file with nonlinear expressions / false: as nl file
     */
    virtual bool nonLinearAsMps() const         { return false; }

    /**
     * @brief highest number of threads which can be specified for the solver by the option -solver-threads / 0: option is not supported for the solver
     */
    virtual int maxSolverThreads() const        { return 0; }

    /**
     * @brief number of threads for the solver specified by the option -solver-threads (with check of the argument)
     * @return          number of threads / 0: not specified
     */
    int solverThreads();

    /**
     * @brief is called for every output line of the solver, also if the output is suppressed
     * @param line      output line (parts of it, if it is very long)
     */
    virtual void checkSolverOutput(const string& line)      { }

    /**
     * @brief starts the solver as external process
     * @return          status of the solver
     */
    int solve();

    /**
     * @brief deletes the tmp folder with all generated files
     */
    void deleteTmpFiles();

private:

    /**
     * @brief reads solver names (upper case) and pathes from the Cmpl solver option file
     * @param ctrl      main object
     * @param data      data object
     * @param fileName  full name of the option file
     * @param bins      return of the binary for each solver name
     */
    static void readSolverPaths(MainControl *ctrl, MainData *data, string fileName, map<string,SolverBin>& bins);

    /**
     * @brief reads solver names (upper case) and pathes from the solver option file of the user (~/.cmpl3/solvers), if there is one
     * @param bins      the binaries specified by the user are inserted here, they replace already existing entries
     * @param problems  return of messages about wrong lines, these lines are ignored
     */
    static void readUserSolverPaths(map<string,SolverBin>& bins, vector<string>& problems);

    /**
     * @brief get full name of the solver option file of the user / empty: no such file is used
     */
    static string userFileName();

    /**
     * @brief get home directory of the user / empty: not known
     */
    static string homeDir();

    /**
     * @brief get whether a file name contains the full path
     */
    static bool isAbsolute(const string& name);

    /**
     * @brief checks whether a file can be the binary of a solver
     * @param path      full name of the file
     * @return          reason why it cannot be executed / empty: file is ok
     */
    static string binProblem(const string& path);

    /**
     * @brief get full name of a file given relative to the directory of the cmpl binary
     */
    static string fullName(MainControl *ctrl, string name);

    /**
     * @brief splits a line of a solver option file: name of the solver, white spaces and path, which can contain spaces
     * @return          false if the path is missing
     */
    static bool getSolverNamePath(const string& line, string& name, string& path);



};

}

#endif // SOLVER_HH
