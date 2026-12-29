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


#include "SolverHiGHS.hh"
#include "../../Control/MainControl.hh"
#include "../../CommonData/Solution.hh"

#include <thread>

// default for number of threads (limited by the number of available cores)
#define HIGHS_DEFAULT_THREADS   4


namespace cmpl
{
/*********** module definition **********/

MODULE_CLASS( solverHighs, SolverHiGHS )


/*********** initialization **********/

/**
     * initialize modul, to call immediately after the constructor.
     * @param ctrl			main object
     * @param data			data object
     * @param name			module name (or alias)
     */
void SolverHiGHS::init(MainControl *ctrl, MainData *data, const char *name)
{
    _solverModule="HIGHS";
    Solver::init(ctrl, data, name);
}


/*********** handling of command line options **********/


/**
     * register command line options options for delivery to this module
     * @param modOptReg		vector to register in
     */
void SolverHiGHS::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
{
    Solver::regModOptions(modOptReg);

}

/**
     * parse single option from command line options, this function is called for every delivered option
     * @param ref			reference number of option registration, should be used for discriminate the options
     * @param prio			priority value of option
     * @param opt			option
     * @return				true if option is used by the module
     */
bool SolverHiGHS::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
{
    if (Solver::parseOption(ref, prio, opt))
        return true;

    return false;
}

/**
     * writes usage info for the module to stream
     * @param s				stream to write to
     */
void SolverHiGHS::usage(ostream& s)
{
    Solver::usage(s);

}

/**
     * run module function
     */
void SolverHiGHS::run()
{
    GET_DATA(OptModel,om);

    if (_solverName=="HIGHS" && !om->exportOnly()  && om->cols().size()>0 ) {
        _ctrl->errHandler().setExecStep("run");

        if (!om->isLinearModel())
            if (om->modelProp().hasConditions())
                _ctrl->errHandler().internalError("HiGHS cannot solve a nonlinear model"  );


        PROTO_OUTL("Start SolverHighs module " << moduleName());

        setBinFullName();

        PROTO_OUTL("SolverHighs: writing instance file " << moduleName());
        //writeInstanceFile("-mps-format highs -mps-format-sos cplex -mps-format-sos cplex");
        writeInstanceFile("-mps-format highs");


        PROTO_OUTL("SolverHighs: solving instance" << moduleName());

        GET_NEW_DATA(Solution,sol);


        string probName = StringStore::modelName(string( modp()->data()->cmplFileBase() ))+".cmpl";
        sol->prepareSolutionData(probName, _solverName, _integerRelaxation, _addConForUnusedVar, _data, this);

        generateCmdLine();

        int ret = solve();

        PROTO_OUTL("SolverHighs: finished solving  and reading solution" << moduleName());

        if (ret>=0)
            readSolFile(sol);

        deleteTmpFiles();
        PROTO_OUTL("End SolverHighs module " << moduleName());
    }
}

/**
 * @brief is called for every output line of the solver, keeps the status of the model
 *        ("Model status        : Infeasible" or in the report for integer models "  Status            Infeasible")
 */
void SolverHiGHS::checkSolverOutput(const string& line)
{
    string l = StringStore::lrTrim(line);
    if (l.compare(0, 13, "Model status ") == 0 && l.find(':') != string::npos)
        _modelStatus = StringStore::lrTrim(l.substr(l.find(':') + 1));
    else if (l.compare(0, 8, "Status  ") == 0)
        _modelStatus = StringStore::lrTrim(l.substr(8));
}

/**
 * @brief name of a temporary file for HiGHS
 * @param path      path of the file
 * @return          under Windows only the name if the path contains other characters than ASCII, otherwise the path
 */
static string highsFileName(const string& path) {
#if defined(_WIN32) || defined(WIN32)
    for (char c : path)
        if ((unsigned char) c > 126)
            return path.substr(path.find_last_of("/\\") + 1);
#endif
    return path;
}

/**
 * @brief writes the Highs option file
 */
void SolverHiGHS::writeOptFile(){

    int threads = solverThreads();
    bool parallel = (threads > 1);
    if (!threads) {
        threads = HIGHS_DEFAULT_THREADS;
        int cores = (int)std::thread::hardware_concurrency();       // 0: unknown
        if (cores > 0 && cores < threads)
            threads = cores;
    }

    try {
        ofstream  optFile( _instanceCmdName.c_str() ) ;

        optFile << "solution_file = \"" << highsFileName(_instanceSolName) <<"\"" << endl;
        optFile << "write_solution_style = 2 " << endl;
        optFile << "write_solution_to_file = True " << endl;
        optFile << "threads = " << threads << endl;
        optFile << " mip_rel_gap = 0.00001  " << endl;

        // without this HiGHS uses only one thread for the branch-and-bound search, regardless of the number of threads
        if (parallel)
            optFile << "parallel = on " << endl;

        for (size_t i=0; i<_solverOpts.size(); i++) {
            optFile << _solverOpts[i].key << " = " << _solverOpts[i].value << endl;
        }
        optFile.close();
    }
    catch (exception& ex) {
        _ctrl->errHandler().internalError( _ctrl->printBuffer("Internal error while writing HiGHS option file >> '%s'", string(ex.what()).c_str() ) ,NULL);
    }
}

/**
  * @brief generates the the solver specific command line for the solver
  */
void SolverHiGHS::generateCmdLine() {
    // HiGHS for Windows cannot open files if the path contains other characters than ASCII, but it can be started in their directory
#if defined(_WIN32) || defined(WIN32)
    if (highsFileName(_instanceFileName) != _instanceFileName)
        _solverDir = _instanceFileName.substr(0, _instanceFileName.find_last_of("/\\"));
#endif
    writeOptFile();

    _solverArgs = { "--options_file", highsFileName(_instanceCmdName), highsFileName(_instanceFileName) };
    _solverStdErr = false;
}


/**
 * @brief reads the solver specific solution file
 * @param sol   pointer to Solution object
 * @param om    pointer to ObtModel object
 */
void SolverHiGHS::readSolFile(Solution* sol) {

    unsigned long lineNr;
    string line;

    lineNr=0;

    unsigned long varIdx=0;
    unsigned long conIdx=0;

    // the objective is one of the rows in the solution file: at the same position as in the instance file, without objective at the end
    const string objRowNr = to_string(sol->objRowPos()+1);

    CmplOutput(cout, "Retrieving solution" );

    try {

        ifstream  solFile( _instanceSolName, ifstream::binary) ;

        if (!solFile.is_open())
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Cannot read solution file '%s'", _instanceSolName.c_str() )  ,NULL);

        SingleSolution solution;

        while ( getline( solFile, line) ) {

            lineNr++;

            line=StringStore::lrTrim(line);
            vector<string> solList;

            StringStore::split(line,solList);


            if (lineNr<=8) {

                if  ((lineNr==1) and ( solList.size()==0 )) {
                    sol->setNrOfSolutions(0);
                    sol->setStatus(_modelStatus.empty() ? "infeasible" : _modelStatus);
                }

                if (lineNr==5) {
                    string solStat = solList[2];

                    if (solList.size() == 4 )
                        solStat += " "+solList[3];

                    if ( (StringStore::contains(solStat,"EMPTY")) or
                         (StringStore::contains(solStat,"INFEASIBLE")) or
                         (StringStore::contains(solStat,"UNBOUNDED")) or
                         (StringStore::contains(solStat,"UNDEFINED")) ) {
                        sol->setNrOfSolutions(0);
                        // for integer models the reason is only part of the output of HiGHS
                        sol->setStatus(_modelStatus.empty() ? solStat : _modelStatus);
                    } else {
                        sol->setNrOfSolutions(1);
                    }

                    solution.setStatus(solStat);
                }

                // without a solution the objective value can be "inf" or "-inf" (e.g. infeasible integer models)
                if (lineNr==8 && sol->nrOfSolutions()>0) {
                    if (solList.size()>=6) {
                        double objVal;
                        if (!StringStore::toDouble(solList[solList.size()-1],objVal))
                            _ctrl->errHandler().internalError("Internal error while reading obValue" ,NULL);
                        solution.setValue(objVal);
                    } else {
                        _ctrl->errHandler().internalError("Internal error while reading obValue" ,NULL);
                    }

                }
            }

            // format of rows and columns: i|j <number> [<status>] <activity> [<marginal>]
            bool conLine = (lineNr>8 && solList.size()>=3 && solList[0]=="i");
            bool varLine = (lineNr>8 && solList.size()>=3 && solList[0]=="j");

            if (conLine && solList[1]==objRowNr)
                continue;

            if ( (conLine && conIdx>=sol->nrOfConstraints()) || (varLine && varIdx>=sol->nrOfVariables()) )
                _ctrl->errHandler().internalError("Internal error while reading solution file: too many rows or columns" ,NULL);

            if ( conLine || varLine ) {

                SolutionElement solElem;
                solElem.setMarginal(0);

                double activity=0;
                double marginal=0;

                int aPos=0;
                int mPos=0;

                if (solList.size()==3) {
                    aPos=2;
                    mPos=-1;

                } else if (solList.size()==5) {
                    aPos=3;
                    mPos=4;

                }

                if (!StringStore::toDouble(solList[aPos],activity))
                    _ctrl->errHandler().internalError("Internal error while reading activity" ,NULL);

                if (mPos>0) {
                    if (!StringStore::toDouble(solList[mPos],marginal))
                        _ctrl->errHandler().internalError("Internal error while reading mariginal" ,NULL);
                }

                solElem.setActivity(activity);
                solElem.setMarginal(marginal);

                if (conLine) {
                    solElem.setModelElement(sol->modelConstraint(conIdx));
                    solution.setConstraint(solElem);
                    conIdx++;
                } else {
                    solElem.setModelElement(sol->modelVariable(varIdx));

                    if (sol->modelVariable(varIdx)->type()!="C") {
                        activity=round(activity);
                        solElem.setActivity(activity);
                    }

                    solution.setVariable(solElem);
                    varIdx++;
                }
            }
        }
        sol->setSolution(solution);

    }
    catch (FileException& e) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("%s: solution file '%s'", e.what(), _instanceSolName.c_str()) ,&e);
    }
}


}
