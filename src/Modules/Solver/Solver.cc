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

#include "Solver.hh"

#include "../../Control/MainControl.hh"
#include "../../Control/FileBase.hh"

#include "../../Control/MainData.hh"
#include "../../CommonData/OptModel.hh"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <cstdio>
#include <vector>
#include <cerrno>
#include <cctype>

#include <sys/stat.h>

#if defined(_WIN32) || defined(WIN32)
    #include <windows.h>
    #include <io.h>
    #include <fcntl.h>
#else
    #include <unistd.h>
    #include <sys/wait.h>
#endif



namespace cmpl
{

// name of the Cmpl solver option file with the solvers and their binaries
#define SOLVER_OPT_FILE     "cmpl.opt"

// solver option file of the user within the home directory, its entries precede the entries of the Cmpl solver option file
#define SOLVER_USER_FILE    "/.cmpl3/solvers"

// environment variable with another name for the solver option file of the user (empty: no such file is used, e.g. on a server)
#define SOLVER_USER_FILE_ENV    "CMPL_SOLVERS"

// solvers which can be specified in the solver option file of the user
static const char *userSolvers[] = { "HIGHS", "SCIP", "CBC", "GLPK", "CPLEX", "GUROBI", NULL };

/**
 * @brief initialize modul, to call immediately after the constructor.
 * @param ctrl  pointer to MainControl object
 * @param data  pointer to MainData object
 * @param name  module name (or alias)
 */
void Solver::init(MainControl *ctrl, MainData *data, const char *name)
{
    ModuleBase::init(ctrl, data, name);

    _solverName="HIGHS";
    _solverPrio=-1;
    _solverBinName = "";

    _solverArgs.clear();
    _solverDir.clear();
    _solverStdErr = true;

    _objName="";
    _objSense="";

    _optFileName = SOLVER_OPT_FILE;

    _solutionPool=false;

    _integerRelaxation=false;

    _addConForUnusedVar=1;

    readOptFile();

}


#define OPTION_SOLVER_SOLVERNAME	10
#define OPTION_SOLVER_OPTION        20
#define OPTION_SOLVER_DISPLAY       30
#define OPTION_SOLVER_INTEGERRELAXATION          40
#define OPTION_OUT_MODEL_MPS_ADD_CON_UV         50
#define OPTION_SOLVER_THREADS       60
#define OPTION_SOLVER_OBJNAME       70



/**
     * register command line options options for delivery to this module
     * @param modOptReg		vector to register in
     */
void Solver::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
{
    ModuleBase::regModOptions(modOptReg);



    REG_CMDL_OPTION( OPTION_SOLVER_SOLVERNAME, "solver", 1, 1, CMDL_OPTION_NEG_NO_ARG, false );

    REG_CMDL_OPTION( OPTION_SOLVER_OPTION, "opt", 2, 200, CMDL_OPTION_NEG_NO_ARG, false );

    REG_CMDL_OPTION( OPTION_SOLVER_DISPLAY, "display", 1, 200, CMDL_OPTION_NEG_NO_ARG, false );

    REG_CMDL_OPTION( OPTION_SOLVER_INTEGERRELAXATION, "int-relax", 0, 0, CMDL_OPTION_NEG_DELIV, false );

    REG_CMDL_OPTION( OPTION_OUT_MODEL_MPS_ADD_CON_UV, "add-con-uv", 0, 1, CMDL_OPTION_NEG_NO_ARG, true );

    REG_CMDL_OPTION( OPTION_SOLVER_THREADS, "solver-threads", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );

    REG_CMDL_OPTION( OPTION_SOLVER_OBJNAME, "obj", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );




}

/**
     * parse single option from command line options, this function is called for every delivered option
     * @param ref			reference number of option registration, should be used for discriminate the options
     * @param prio			priority value of option
     * @param opt			option
     * @return				true if option is used by the module
     */
bool Solver::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
{
    if (ModuleBase::parseOption(ref, prio, opt))
        return true;

    switch (ref) {

    case OPTION_SOLVER_DISPLAY:
        if (!opt->neg()) {
            string dispOpt = (*opt)[0];
            if (StringStore::upperCase(dispOpt)=="SOLUTIONPOOL")
                _solutionPool=true;
        }

        return true;

    case OPTION_SOLVER_SOLVERNAME:
        // -solver on the command line goes before %solver in the cmpl header, with the same priority the last one counts, as also in the extension SolverSelect
        if (!opt->neg() && prio >= _solverPrio) {
            _solverPrio = prio;
            string solverName = (*opt)[0];
            _solverName=StringStore::upperCase(solverName);
            if (!isImplemented(_solverName))
                _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("Solver '%s' is not supported", solverName.c_str()), opt->loc(true) );
        }

        return true;

    case  OPTION_SOLVER_OPTION:
        if (!opt->neg()) {
            string solverName = (*opt)[0];
            solverName = StringStore::lrTrim(StringStore::upperCase(solverName));

            if (solverName==_solverModule) {

                for (size_t i=1; i<opt->size();i++) {
                    string option=(*opt)[i];

                    // the options are written line by line to files with commands or options of the solver
                    if (any_of(option.begin(), option.end(), [](unsigned char c) { return (c < ' ' && c != '\t') || c == 0x7f; })) {
                        _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("option for solver '%s' contains control characters", solverName.c_str()), opt->loc(true));
                        continue;
                    }

                    vector <string> optList;
                    StringStore::split(option,optList,"=");
                    solverOption solOpt;
                    solOpt.key=optList[0];
                    if (optList.size()>1)
                        solOpt.value=optList[1];
                    else
                        solOpt.value="";
                   _solverOpts.push_back(solOpt);
                }
            }
        }
        return true;

    case OPTION_SOLVER_INTEGERRELAXATION:
        _integerRelaxation=true;
        return true;


    case OPTION_OUT_MODEL_MPS_ADD_CON_UV:
                if (opt->neg()) {
                    _addConForUnusedVar = 0;
                }
                else if (opt->size() == 0) {
                    _addConForUnusedVar = 1;
                }
                else {
                    _addConForUnusedVar = opt->argAsInt(0, _ctrl);
                    if (_addConForUnusedVar > 2)
                        _addConForUnusedVar = 2;
                    else if (_addConForUnusedVar < 0)
                        _addConForUnusedVar = 0;
                }
                return true;

    case OPTION_SOLVER_THREADS:
        // the argument is checked in solverThreads(), so that an error is only reported by the module of the used solver
        _solverThreadsArg = (opt->neg() ? "" : (*opt)[0]);
        _solverThreadsLoc = opt->loc(true);
        return true;

    case OPTION_SOLVER_OBJNAME:
        // is given to the module writing the instance file
        _objName = (opt->neg() ? "" : (*opt)[0]);
        return true;
     }
    return false;
}

/**
     * writes usage info for the module to stream
     * @param s				stream to write to
     */
void Solver::usage(ostream& s)
{
    ModuleBase::usage(s);

    s << "  -solver <solverName>                       specifies the Solver to be invoked" << endl;
    s << "  -opt <solverName> [<option>[=<val>] ...]   specifies the Solver to be invoked" << endl;
    s << "  -obj <name>                                name of the objective function to be used (default: the first one)" << endl;
    s << "  -solver-threads <n>                        number of threads used by the solver, only for HiGHS and SCIP" << endl;
    s << "                                             (n>1: HiGHS with parallel search, SCIP with concurrent solving)" << endl;
    s << "                                             (default: no parallel search and no concurrent solving)" << endl;
    s << "                                             (programs of own solvers are specified in ~/.cmpl3/solvers" << endl;
    s << "                                              with one line <solverName> <path> per solver)" << endl;
}


/**
* @brief reads the Cmpl solver option file and the solver option file of the user
*/
void Solver::readOptFile() {
    string fileName(fullName(_ctrl, _optFileName));

    try {
        readSolverPaths(_ctrl, _data, fileName, _solverBins);
    }
    catch (FileException& e) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("%s: option file '%s'", e.what(), fileName.c_str()) ,&e);
    }

    // problems are reported in setBinFullName(), so only by the module of the used solver
    readUserSolverPaths(_solverBins, _userFileProblems);
}

/**
 * @brief reads solver names (upper case) and pathes from the Cmpl solver option file
 * @param ctrl      main object
 * @param data      data object
 * @param fileName  full name of the option file
 * @param bins      return of the binary for each solver name
 */
void Solver::readSolverPaths(MainControl *ctrl, MainData *data, string fileName, map<string,SolverBin>& bins) {
    FileInput inFile;
    inFile.setFile(data, IO_MODE_FILE, &fileName, NULL, true);
    istream *inStr = inFile.open();

    string lineStr;
    while (getline(*inStr, lineStr)) {
        lineStr = StringStore::lrTrim(lineStr);
        if (lineStr.empty() || lineStr[0] == '#')
            continue;

        string solver;
        SolverBin bin;
        if (!getSolverNamePath(lineStr, solver, bin.path))
            ctrl->errHandler().internalError(ctrl->printBuffer("Internal error in cmpl.opt for entry <'%s'>", lineStr.c_str())  );

        bin.path = fullName(ctrl, bin.path);
        bin.user = false;
        bins[solver] = bin;
    }
    inFile.close();
}

/**
 * @brief reads solver names (upper case) and pathes from the solver option file of the user, if there is one
 * @param bins      the binaries specified by the user are inserted here, they replace already existing entries
 * @param problems  return of messages about wrong lines, these lines are ignored
 */
void Solver::readUserSolverPaths(map<string,SolverBin>& bins, vector<string>& problems) {
    string fileName = userFileName();
    if (fileName.empty())
        return;

    ifstream f(fileName.c_str());
    string lineStr;
    for (int lineNr = 1; getline(f, lineStr); lineNr++) {
        // byte order mark written by some editors
        if (lineNr == 1 && StringStore::startsWith(lineStr, "\xEF\xBB\xBF"))
            lineStr.erase(0, 3);

        lineStr = StringStore::lrTrim(lineStr);
        if (lineStr.empty() || lineStr[0] == '#')
            continue;

        string solver, problem;
        SolverBin bin;
        bool hasPath = getSolverNamePath(lineStr, solver, bin.path);

        const char **known = userSolvers;
        while (*known && solver != *known)
            known++;

        if (!*known)
            problem = "unknown solver '" + solver + "'";
        else if (!hasPath)
            problem = "path for solver " + solver + " is missing";
        else {
            if (bin.path[0] == '~' && bin.path.size() > 1 && (bin.path[1] == '/' || bin.path[1] == '\\'))
                bin.path = homeDir() + bin.path.substr(1);
            if (!isAbsolute(bin.path))
                problem = "path for solver " + solver + " has to be absolute or to start with ~/";
        }

        if (!problem.empty()) {
            problems.push_back(fileName + ", line " + to_string(lineNr) + ": " + problem + ", the line is ignored");
            continue;
        }

        bin.user = true;
        bins[solver] = bin;
    }
}

/**
 * @brief get full name of the solver option file of the user / empty: no such file is used
 */
string Solver::userFileName() {
    const char *fn = getenv(SOLVER_USER_FILE_ENV);
    if (fn)
        return fn;

    string home = homeDir();
    return (home.empty() ? home : home + SOLVER_USER_FILE);
}

/**
 * @brief get home directory of the user / empty: not known
 */
string Solver::homeDir() {
#if defined(_WIN32) || defined(WIN32)
    const char *home = getenv("USERPROFILE");
#else
    const char *home = getenv("HOME");
#endif
    return (home ? home : "");
}

/**
 * @brief get whether a file name contains the full path
 */
bool Solver::isAbsolute(const string& name) {
#if defined(_WIN32) || defined(WIN32)
    return ((name.size() > 2 && name[1] == ':' && (name[2] == '\\' || name[2] == '/')) || StringStore::startsWith(name, "\\\\"));
#else
    return (!name.empty() && name[0] == '/');
#endif
}

/**
 * @brief checks whether a file can be the binary of a solver
 * @param path      full name of the file
 * @return          reason why it cannot be executed / empty: file is ok
 */
string Solver::binProblem(const string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0)
        return "file does not exist";
    if ((st.st_mode & S_IFMT) == S_IFDIR)
        return "this is a folder, but the program itself is needed";
#if !defined(_WIN32) && !defined(WIN32)
    if (access(path.c_str(), X_OK) != 0)
        return "file is not executable";
#endif
    return "";
}

/**
 * @brief Returns true if the solver is listed in the Cmpl solver option file and its binary exists, or if it is specified by the user
 * @param ctrl          main object
 * @param data          data object
 * @param solverName    solver to be checked (upper case)
 */
bool Solver::isAvailable(MainControl *ctrl, MainData *data, const string& solverName) {
    map<string,SolverBin> bins;
    vector<string> problems;

    try {
        readSolverPaths(ctrl, data, fullName(ctrl, SOLVER_OPT_FILE), bins);
    }
    catch (FileException&) {
        return false;
    }
    readUserSolverPaths(bins, problems);

    map<string,SolverBin>::iterator it = bins.find(solverName);
    if (it == bins.end())
        return false;

    // a wrong path specified by the user has to lead to an error message and not to another solver
    return (it->second.user || binProblem(it->second.path).empty());
}

/**
 * @brief sets the full path to the solver binary and checks whether it can be executed
 */
void Solver::setBinFullName(){
    LocationInfo loc(PositionInfo(POSITION_TYPE_DESCR, "(solver)"));
    for (size_t i = 0; i < _userFileProblems.size(); i++)
        _ctrl->errHandler().error(ERROR_LVL_WARN, _userFileProblems[i].c_str(), loc);

    if (!isImplemented(_solverName))
        _ctrl->errHandler().internalError( _ctrl->printBuffer("Solver '%s' is not supported", _solverName.c_str()) );

    const SolverBin& bin = _solverBins[_solverName];
    _solverBinName = bin.path;

    string problem = binProblem(bin.path);
    if (problem.empty())
        return;

    string msg = "Solver " + _solverName + " cannot be used, " + problem + ": '" + bin.path + "'";
    string userFile = userFileName();
    if (bin.user)
        msg += " (specified in " + userFile + ")";
    else if (!userFile.empty())
        msg += ". If the solver is installed elsewhere, specify its program in " + userFile + " with the line: " + _solverName + " <path>";
    _ctrl->errHandler().internalError(msg.c_str());
}

/**
 * @brief Returns true if the solver is implemented
 * @param SolverName    solver to be checked
 * @return
 */
bool Solver::isImplemented(string solverName){
    return (_solverBins.find(solverName) != _solverBins.end());
}

/**
 * @brief writes the generated Mps into the tmp folder (or a file with nonlinear expressions, if the model is general nonlinear)
 */
void Solver::writeInstanceFile(string opts) {
    if (!_tmpDir.create(true))
        _ctrl->errHandler().internalError("Cannot create a directory for temporary files");

    _instanceFileName = _tmpDir.file("instance.mps");
    _instanceSolName = _tmpDir.file("instance.sol");
    _instanceCmdName = _tmpDir.file("instance.cmd");

    GET_DATA(OptModel,om);
    bool nl = om->nonLinear();
    if (nl && !supportsNonLinear())
        _ctrl->errHandler().internalError( _ctrl->printBuffer("%s cannot solve a general nonlinear model, please use a solver for nonlinear models (e.g. -solver scip)", _solverName.c_str()) );

    bool nlFile = (nl && !nonLinearAsMps());
    if (nlFile)
        _instanceFileName = _tmpDir.file("instance.nl");   // creates also files with names: .col and .row

    CmdLineOptList clOpts;
    PositionInfo pos(POSITION_TYPE_DESCR, "(internal)");

    opts += _ctrl->printBuffer((nlFile ? " -nls \"%s\"" : (nl ? " -mps-nls \"%s\"" : " -fms \"%s\"")), _instanceFileName.c_str());

    if (_isSilent)
        opts += "  -silent";

    if (_integerRelaxation)
        opts += " -int-relax";

    // has to be the same as for the solution data, because most solvers deliver the solution without names
    // (with explicit priority, otherwise the option is ignored if the user has specified it in the command line)
    opts += _ctrl->printBuffer(" -add-con-uv!!! %d", _addConForUnusedVar);

    clOpts.addOption(opts, pos);

    // as separate option object, because the name can contain any characters (with explicit priority as above)
    if (!_objName.empty()) {
        string objOpt = "-obj!!!";
        clOpts.addOption(objOpt, pos, true)->arg(_objName, pos);
    }

    _ctrl->runModuleFunc((nlFile ? "writeNl" : (nl ? "writeMpsNl" : "writeMps")), &clOpts);

    if (!FileBase::exists(_instanceFileName)) {
        _ctrl->errHandler().internalError( _ctrl->printBuffer("Instance file %s does not exist", _instanceFileName.c_str())  );
    }

}

/**
 * @brief deletes all generated files in the tmp folder
 */
void Solver::deleteTmpFiles() {
    _tmpDir.remove();
}

/**
 * @brief get full name of a file given relative to the directory of the cmpl binary
 */
string Solver::fullName(MainControl *ctrl, string name) {
    char dirSepChar = (ctrl->binFullName() ? FileBase::getDirSepChar(ctrl->binFullName()->c_str()) : '\0');

    string sep;
    sep.push_back(dirSepChar);

    if (!StringStore::startsWith(name,sep)  && !(name.size()>1 && name[1]==':'))
        name = FileBase::replFileInPath(ctrl->binFullName(), &name, dirSepChar);

    return name;
}

/**
 * @brief number of threads for the solver specified by the option -solver-threads (with check of the argument)
 * @return          number of threads / 0: not specified
 */
int Solver::solverThreads() {
    if (_solverThreadsArg.empty())
        return 0;

    int maxThreads = maxSolverThreads();
    if (!maxThreads) {
        _ctrl->errHandler().error(ERROR_LVL_WARN, _ctrl->printBuffer("Option -solver-threads is not supported for solver %s and is ignored, please use -opt", _solverName.c_str()), _solverThreadsLoc);
        return 0;
    }

    bool digits = (_solverThreadsArg.find_first_not_of("0123456789") == string::npos);
    int threads = (digits && _solverThreadsArg.size() <= 6 ? stoi(_solverThreadsArg) : 0);
    if (threads < 1 || threads > maxThreads)
        _ctrl->errHandler().error(ERROR_LVL_FATAL, _ctrl->printBuffer("Argument '%s' for option -solver-threads is not valid, a number from 1 to %d is needed for solver %s", _solverThreadsArg.c_str(), maxThreads, _solverName.c_str()), _solverThreadsLoc);

    return threads;
}

/**
 * @brief name of a temporary file for the solver, for solvers which under Windows cannot open files if the path contains
 *        other characters than ASCII: then only the name, and the solver is started in the directory of the file
 * @param path      path of the file
 * @return          name for the solver, always the path if it contains only ASCII characters and under other systems
 */
string Solver::solverFileName(const string& path) {
#if defined(_WIN32) || defined(WIN32)
    for (char c : path) {
        if ((unsigned char) c > 126) {
            size_t pos = path.find_last_of("/\\");
            _solverDir = path.substr(0, pos);
            return path.substr(pos + 1);
        }
    }
#endif
    return path;
}

/**
 * @brief adds an option specified by the user to the arguments for the solver
 * @param opt       option, it is split at white spaces outside of quotation marks
 */
void Solver::addSolverArgs(const string& opt) {
    string arg;
    bool inArg = false;
    char quote = '\0';

    auto add = [&]() {
#if !defined(_WIN32) && !defined(WIN32)
        const char *home = getenv("HOME");
        if (home && (arg == "~" || StringStore::startsWith(arg, "~/")))
            arg.replace(0, 1, home);
#endif
        _solverArgs.push_back(arg);
        arg.clear();
        inArg = false;
    };

    for (char c : opt) {
        if (quote) {
            if (c == quote)
                quote = '\0';
            else
                arg += c;
        }
        else if (c == '"' || c == '\'') {
            quote = c;
            inArg = true;
        }
        else if (isspace((unsigned char) c)) {
            if (inArg)
                add();
        }
        else {
            arg += c;
            inArg = true;
        }
    }
    if (inArg)
        add();
}

#if defined(_WIN32) || defined(WIN32)
/**
 * @brief quotes an argument for the command line of a program, as programs under Windows split it (CommandLineToArgvW)
 */
static string quotedArg(const string& arg) {
    if (!arg.empty() && arg.find_first_of(" \t\n\v\"") == string::npos)
        return arg;

    string res = "\"";
    size_t bs = 0;
    for (char c : arg) {
        if (c == '\\') {
            bs++;
            continue;
        }
        // backslashes are only special before a quotation mark
        res.append(c == '"' ? 2 * bs + 1 : bs, '\\');
        bs = 0;
        res += c;
    }
    res.append(2 * bs, '\\');
    return res + "\"";
}
#endif

/**
 * @brief starts the solver as external process
 * @return          status of the solver
 */
int Solver::solve() {

    int buffSize = 1024;
    char buffer[buffSize];
    int ret;

    if (_solverArgs.empty()) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("Internal error, no cmd line for solver '%s' specified", _solverName.c_str())  );
    }

    // warning, if the option -solver-threads is not supported for the solver
    if (!maxSolverThreads())
        solverThreads();

    CmplOutput(cout, "Solving instance using " + _solverName   );

    try {

#if defined(_WIN32) || defined(WIN32)

        // run the solver via a job object, so that the OS kills it (and anything it may have
        // spawned) as soon as this cmpl process ends, regardless of how it ends

        SECURITY_ATTRIBUTES saAttr;
        saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
        saAttr.bInheritHandle = TRUE;
        saAttr.lpSecurityDescriptor = NULL;

        HANDLE hReadPipe = NULL, hWritePipe = NULL;
        if (!CreatePipe(&hReadPipe, &hWritePipe, &saAttr, 0)) {
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Cannot execute solver '%s'", _solverName.c_str()));
        }
        SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOA si;
        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdOutput = hWritePipe;
        si.hStdError = hWritePipe;

        PROCESS_INFORMATION pi;
        ZeroMemory(&pi, sizeof(pi));

        HANDLE hJob = CreateJobObjectA(NULL, NULL);
        if (hJob) {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli;
            ZeroMemory(&jeli, sizeof(jeli));
            jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            SetInformationJobObject(hJob, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli));
        }

        // Windows runs a batch file with cmd.exe, for which these characters have a special meaning also in quotation marks
        string ext = StringStore::lowerCase(_solverBinName.substr(_solverBinName.size() < 4 ? 0 : _solverBinName.size() - 4));
        bool batch = (ext == ".bat" || ext == ".cmd");

        string winCmdLine = "\"" + _solverBinName + "\"";
        for (const string& a : _solverArgs) {
            if (batch && a.find_first_of("%!^&|<>\"\r\n") != string::npos)
                _ctrl->errHandler().internalError(_ctrl->printBuffer("Argument for solver %s contains a character that is not possible for a batch file: '%s'", _solverName.c_str(), a.c_str()));
            winCmdLine += " " + quotedArg(a);
        }
        vector<char> cmdLineBuf(winCmdLine.begin(), winCmdLine.end());
        cmdLineBuf.push_back('\0');

        BOOL started = CreateProcessA((batch ? NULL : _solverBinName.c_str()), cmdLineBuf.data(), NULL, NULL, TRUE,
                                       CREATE_NO_WINDOW, NULL, (_solverDir.empty() ? NULL : _solverDir.c_str()), &si, &pi);

        CloseHandle(hWritePipe);

        if (!started) {
            CloseHandle(hReadPipe);
            if (hJob)
                CloseHandle(hJob);
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Cannot execute solver '%s'", _solverName.c_str()));
        }

        // ties the solver process' lifetime to this process: if this process ends for any
        // reason, Windows closes hJob and (because of KILL_ON_JOB_CLOSE) kills the solver
        if (hJob)
            AssignProcessToJobObject(hJob, pi.hProcess);
        TmpDir::setProcessGroup(hJob);

        FILE* pipe = _fdopen(_open_osfhandle((intptr_t) hReadPipe, _O_RDONLY), "r");

        while (fgets(buffer, buffSize, pipe) != NULL) {
            checkSolverOutput(buffer);
            if (!_isSilent) {
                cout << buffer ;//<< endl;
                cout << flush ;
            }
        }

        if (!_isSilent)
            cout << endl <<endl;;

        fclose(pipe); // also closes hReadPipe

        WaitForSingleObject(pi.hProcess, INFINITE);

        DWORD exitCode = 0;
        GetExitCodeProcess(pi.hProcess, &exitCode);
        ret = (int) exitCode;

        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        TmpDir::setProcessGroup(NULL);
        if (hJob)
            CloseHandle(hJob);

#else

        // run the solver in its own process group, so that a signal hitting this cmpl process
        // can be forwarded to the whole group (the solver and anything it may have spawned)

        // without a shell, so that options in a cmpl file cannot contain commands
        vector<char *> argv;
        argv.push_back((char *) _solverBinName.c_str());
        for (string& a : _solverArgs)
            argv.push_back((char *) a.c_str());
        argv.push_back(NULL);

        int pipeFd[2];
        if (pipe(pipeFd) == -1) {
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Cannot execute solver '%s'", _solverName.c_str()));
        }

        // a signal must not arrive before the solver is known to the handler
        TmpDir::blockSignals(true);
        pid_t pid = fork();

        if (pid < 0) {
            TmpDir::blockSignals(false);
            close(pipeFd[0]);
            close(pipeFd[1]);
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Cannot execute solver '%s'", _solverName.c_str()));
        }

        if (pid == 0) {
            setpgid(0, 0);
            TmpDir::resetSignals();
            TmpDir::blockSignals(false);

            close(pipeFd[0]);
            dup2(pipeFd[1], STDOUT_FILENO);
            if (_solverStdErr)
                dup2(pipeFd[1], STDERR_FILENO);
            close(pipeFd[1]);

            // the solver is a direct child, so its end can be awaited after a signal
            execv(_solverBinName.c_str(), argv.data());
            _exit(errno == ENOENT ? 127 : 126);     // like a shell
        }

        setpgid(pid, pid); // also called by parent to avoid a race with the child's own setpgid()
        close(pipeFd[1]);

        TmpDir::setProcessGroup(pid);
        TmpDir::blockSignals(false);

        FILE* pipe = fdopen(pipeFd[0], "r");

        while (fgets(buffer, buffSize, pipe) != NULL) {
            checkSolverOutput(buffer);
            if (!_isSilent) {
                cout << buffer ;//<< endl;
                cout << flush ;
            }
        }

        if (!_isSilent)
            cout << endl <<endl;;

        fclose(pipe);

        int status = 0;
        pid_t waitRes = waitpid(pid, &status, 0);
        TmpDir::setProcessGroup(0);
        if (waitRes == -1) {
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Solver '%s' finished with failures", _solverName.c_str()));
        }

        ret = WIFEXITED(status) ? WEXITSTATUS(status) : (WIFSIGNALED(status) ? 128 + WTERMSIG(status) : -1);     // like the shell

#endif

    } catch (exception const& e) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("Solver '%s' finished with failures: %s", _solverName.c_str(), e.what()));
    }

#if !defined(_WIN32) && !defined(WIN32)
    // exit codes of the shell: program cannot be executed or is not found
    if (ret == 126 || ret == 127)
        _ctrl->errHandler().internalError(_ctrl->printBuffer("Program of solver %s cannot be started: '%s'", _solverName.c_str(), _solverBinName.c_str()));
#endif

    return ret;
}

/**
 * @brief splits a line of a solver option file: name of the solver, white spaces and path, which can contain spaces
 * @param line      line without white spaces at begin and end
 * @param name      return of the name in upper case
 * @param path      return of the path, without quotation marks around it
 * @return          false if the path is missing
 */
bool Solver::getSolverNamePath(const string& line, string& name, string& path) {
    size_t pos = line.find_first_of(WHITE_SPACES);
    name = StringStore::upperCase(line.substr(0, pos));
    path = (pos == string::npos ? "" : StringStore::lrTrim(line.substr(pos)));

    if (path.size() > 1 && path[0] == '"' && path[path.size() - 1] == '"')
        path = path.substr(1, path.size() - 2);

    return !path.empty();
}


}
