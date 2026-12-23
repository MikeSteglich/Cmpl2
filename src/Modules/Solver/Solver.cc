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

#include <cstdlib>
#include <iomanip>
#include <cstdio>
#include <vector>

#if defined(_WIN32) || defined(WIN32)
    #include <windows.h>
    #include <io.h>
    #include <fcntl.h>
#else
    #include <unistd.h>
    #include <csignal>
    #include <sys/wait.h>
#endif



namespace cmpl
{

// name of the Cmpl solver option file with the solvers and their binaries
#define SOLVER_OPT_FILE     "cmpl.opt"

#if !defined(_WIN32) && !defined(WIN32)
namespace {

    // pid (== process group id, see solve()) of the currently running solver child process, or 0 if none is running
    volatile sig_atomic_t g_runningSolverPgid = 0;

    // forwards the signal that just hit this (cmpl) process to the whole process group of the
    // solver child (covering the shell and anything it may have spawned), then restores the
    // default disposition and re-raises the signal so this process terminates the normal way
    void forwardSignalToSolverAndReraise(int sig) {
        if (g_runningSolverPgid > 0)
            killpg((pid_t) g_runningSolverPgid, sig);

        signal(sig, SIG_DFL);
        raise(sig);
    }

    void installSolverSignalHandlers() {
        signal(SIGINT, forwardSignalToSolverAndReraise);
        signal(SIGTERM, forwardSignalToSolverAndReraise);
        signal(SIGHUP, forwardSignalToSolverAndReraise);
    }

    void restoreSolverSignalHandlers() {
        signal(SIGINT, SIG_DFL);
        signal(SIGTERM, SIG_DFL);
        signal(SIGHUP, SIG_DFL);
    }

    // RAII guard: while alive, SIGINT/SIGTERM/SIGHUP hitting this process are forwarded to "pgid"
    struct SolverSignalGuard {
        explicit SolverSignalGuard(pid_t pgid) {
            g_runningSolverPgid = pgid;
            installSolverSignalHandlers();
        }
        ~SolverSignalGuard() {
            g_runningSolverPgid = 0;
            restoreSolverSignalHandlers();
        }
    };

}
#endif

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
    _solverBinName = "";

#ifdef _WIN32
    _instanceBaseName = FileBase::getTmpPath()+FileBase::getTmpFileName("_cmpl_",100000);

#else
    char tmpFilename[L_tmpnam];
    std::tmpnam(tmpFilename);
    _instanceBaseName = tmpFilename;
#endif

    _instanceFileName = _instanceBaseName+".mps";
    _instanceSolName = _instanceBaseName+".sol";
    _instanceCmdName = _instanceBaseName+".cmd";

    _solverCmdLine="";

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
        if (!opt->neg()) {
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
    s << "  -solver-threads <n>                        number of threads used by the solver, only for HiGHS and SCIP" << endl;
    s << "                                             (n>1: HiGHS with parallel search, SCIP with concurrent solving)" << endl;
    s << "                                             (default: no parallel search and no concurrent solving)" << endl;
}


/**
* @brief reads the Cmpl solver option file
*/
void Solver::readOptFile() {
    string fileName(fullName(_ctrl, _optFileName));

    try {
        readSolverPaths(_ctrl, _data, fileName, _implementedSolvers, _solverBinNames);
    }
    catch (FileException& e) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("%s: option file '%s'", e.what(), fileName.c_str()) ,&e);
    }
}

/**
 * @brief reads solver names (upper case) and pathes from the Cmpl solver option file
 * @param ctrl      main object
 * @param data      data object
 * @param fileName  full name of the option file
 * @param names     return of the solver names
 * @param paths     return of the path for each solver name
 */
void Solver::readSolverPaths(MainControl *ctrl, MainData *data, string fileName, vector<string>& names, map<string,string>& paths) {
    FileInput inFile;
    inFile.setFile(data, IO_MODE_FILE, &fileName, NULL, true);
    istream *inStr = inFile.open();

    string lineStr;
    while (getline(*inStr, lineStr)) {
        if (!StringStore::startsWith(StringStore::lTrim(lineStr),"#") && (!StringStore::lrTrim(lineStr).empty())) {

            string solver, solverPath;
            getSolverNamePath(ctrl, lineStr, solver ,solverPath);
            solver=StringStore::upperCase(solver);

            names.push_back(solver);
            paths[solver]=solverPath;
        }
    }
    inFile.close();
}

/**
 * @brief Returns true if the solver is listed in the Cmpl solver option file and its binary exists
 * @param ctrl          main object
 * @param data          data object
 * @param solverName    solver to be checked (upper case)
 */
bool Solver::isAvailable(MainControl *ctrl, MainData *data, const string& solverName) {
    vector<string> names;
    map<string,string> paths;

    try {
        readSolverPaths(ctrl, data, fullName(ctrl, SOLVER_OPT_FILE), names, paths);
    }
    catch (FileException&) {
        return false;
    }

    map<string,string>::iterator it = paths.find(solverName);
    return (it != paths.end() && FileBase::exists(fullName(ctrl, it->second)));
}

/**
 * @brief sets the full path to the solver binary
 */
void Solver::setBinFullName(){
    if (!isImplemented(_solverName))
        _ctrl->errHandler().internalError( _ctrl->printBuffer("Solver '%s' is not supported", _solverName.c_str()) );

    _solverBinName=_solverBinNames[_solverName];
    replaceFullBinName();
}

/**
 * @brief Returns true if the solver is implemented
 * @param SolverName    solver to be checked
 * @return
 */
bool Solver::isImplemented(string solverName){
    return (find(_implementedSolvers.begin(), _implementedSolvers.end(), solverName) != _implementedSolvers.end() );
}

/**
 * @brief writes the generated Mps into the tmp folder (or nl file, if the model is general nonlinear)
 */
void Solver::writeInstanceFile(string opts) {
    deleteTmpFiles();

    GET_DATA(OptModel,om);
    bool nl = om->nonLinear();
    if (nl && !supportsNonLinear())
        _ctrl->errHandler().internalError( _ctrl->printBuffer("%s cannot solve a general nonlinear model, please use a solver for nonlinear models (e.g. -solver scip)", _solverName.c_str()) );

    if (nl)
        _instanceFileName = _instanceBaseName+".nl";

    CmdLineOptList clOpts;
    PositionInfo pos(POSITION_TYPE_DESCR, "(internal)");

    opts += _ctrl->printBuffer((nl ? " -nls %s" : " -fms %s"), _instanceFileName.c_str());

    if (_isSilent)
        opts += "  -silent";

    if (_integerRelaxation)
        opts += " -int-relax";

    // has to be the same as for the solution data, because most solvers deliver the solution without names
    // (with explicit priority, otherwise the option is ignored if the user has specified it in the command line)
    opts += _ctrl->printBuffer(" -add-con-uv!!! %d", _addConForUnusedVar);

    clOpts.addOption(opts, pos);
    _ctrl->runModuleFunc((nl ? "writeNl" : "writeMps"), &clOpts);

    if (!FileBase::exists(_instanceFileName)) {
        _ctrl->errHandler().internalError( _ctrl->printBuffer("Instance file %s does not exist", _instanceFileName.c_str())  );
    }

}

/**
 * @brief deletes all generated files in the tmp folder
 */
void Solver::deleteTmpFiles() {
    if (FileBase::exists(_instanceFileName))
        remove(_instanceFileName.c_str());

    // files with names for nl file
    for (const char *ext : { ".col", ".row" }) {
        string nameFile = _instanceBaseName+ext;
        if (FileBase::exists(nameFile))
            remove(nameFile.c_str());
    }

    if (FileBase::exists(_instanceSolName))
        remove(_instanceSolName.c_str());

    if (FileBase::exists(_instanceCmdName))
        remove(_instanceCmdName.c_str());
}

/**
 * @brief Neccessary to setting up the binary
 */
void Solver::replaceFullBinName() {
    _solverBinName = fullName(_ctrl, _solverBinName);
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
 * @brief starts the solver as external process
 * @return          status of the solver
 */
int Solver::solve() {

    int buffSize = 1024;
    char buffer[buffSize];
    int ret;

    //cout << _solverBinName << endl;
    if (!FileBase::exists(_solverBinName)) {
        _ctrl->errHandler().internalError( _ctrl->printBuffer("Binary for solver %s does not exist: '%s'", _solverName.c_str(), _solverBinName.c_str()) );
    }

    if (_solverCmdLine.empty()) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("Internal error, no cmd line for solver '%s' specified", _solverName.c_str())  );
    }

    // warning, if the option -solver-threads is not supported for the solver
    if (!maxSolverThreads())
        solverThreads();

    CmplOutput(cout, "Solving instance using " + _solverName   );

#if defined(_WIN32) || defined(WIN32)
    _solverCmdLine="\""+_solverCmdLine+"\"";
#endif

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

        string winCmdLine = "cmd.exe /c " + _solverCmdLine;
        vector<char> cmdLineBuf(winCmdLine.begin(), winCmdLine.end());
        cmdLineBuf.push_back('\0');

        BOOL started = CreateProcessA(NULL, cmdLineBuf.data(), NULL, NULL, TRUE,
                                       CREATE_NO_WINDOW, NULL, NULL, &si, &pi);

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
        if (hJob)
            CloseHandle(hJob);

#else

        // run the solver in its own process group, so that a signal hitting this cmpl process
        // can be forwarded to the whole group (the shell and anything it may have spawned)

        int pipeFd[2];
        if (pipe(pipeFd) == -1) {
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Cannot execute solver '%s'", _solverName.c_str()));
        }

        pid_t pid = fork();

        if (pid < 0) {
            close(pipeFd[0]);
            close(pipeFd[1]);
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Cannot execute solver '%s'", _solverName.c_str()));
        }

        if (pid == 0) {
            setpgid(0, 0);

            close(pipeFd[0]);
            dup2(pipeFd[1], STDOUT_FILENO);
            close(pipeFd[1]);

            execl("/bin/sh", "sh", "-c", _solverCmdLine.c_str(), (char*) NULL);
            _exit(127);
        }

        setpgid(pid, pid); // also called by parent to avoid a race with the child's own setpgid()
        close(pipeFd[1]);

        SolverSignalGuard solverSignalGuard(pid);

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
        if (waitpid(pid, &status, 0) == -1) {
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Solver '%s' finished with failures", _solverName.c_str()));
        }

        ret = WIFEXITED(status) ? WEXITSTATUS(status) : -1;

#endif

    } catch (exception const& e) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("Solver '%s' finished with failures: %s", _solverName.c_str(), e.what()));
    }

    return ret;
}

void Solver::getSolverNamePath(MainControl *ctrl, const string& str, string& name, string& path) {
    size_t pos = str.find_first_of(WHITE_SPACES);

    if (pos==std::string::npos)
        ctrl->errHandler().internalError(ctrl->printBuffer("Internal error in cmpl.opt for entry <'%s'>", str.c_str())  );

    name = str.substr(0,pos);
    path = str.substr(pos+1);

    name = StringStore::lrTrim(name);
    path =StringStore::lrTrim(path);
}


}
