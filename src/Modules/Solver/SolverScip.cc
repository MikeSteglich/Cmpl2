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


#include "SolverScip.hh"
#include "../../Control/MainControl.hh"
#include "../../CommonData/Solution.hh"


namespace cmpl
{
/*********** module definition **********/

MODULE_CLASS( solverScip, SolverScip )


/*********** initialization **********/

/**
     * initialize modul, to call immediately after the constructor.
     * @param ctrl			main object
     * @param data			data object
     * @param name			module name (or alias)
     */
void SolverScip::init(MainControl *ctrl, MainData *data, const char *name)
{
    _solverModule="SCIP";
    _threads=1;
    Solver::init(ctrl, data, name);
}


/*********** handling of command line options **********/


/**
     * register command line options options for delivery to this module
     * @param modOptReg		vector to register in
     */
void SolverScip::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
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
bool SolverScip::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
{
    if (Solver::parseOption(ref, prio, opt))
        return true;

    return false;
}

/**
     * writes usage info for the module to stream
     * @param s				stream to write to
     */
void SolverScip::usage(ostream& s)
{
    Solver::usage(s);

}

/**
     * run module function
     */
void SolverScip::run()
{
    GET_DATA(OptModel,om);

    if (_solverName=="SCIP" && !om->exportOnly()  && om->cols().size()>0 ) {
        _ctrl->errHandler().setExecStep("run");

        if (!om->isLinearModel())
            if (om->modelProp().hasConditions())
                _ctrl->errHandler().internalError("SCIP cannot solve a nonlinear model"  );


        PROTO_OUTL("Start SolverScip module " << moduleName());

        setBinFullName();

        PROTO_OUTL("SolverScip: writing instance file " << moduleName());
        writeInstanceFile("-mps-format scip -mps-format-sos cplex -mps-format-qp cplex -nl-format scip");

        PROTO_OUTL("SolverScip: solving instance" << moduleName());

        GET_NEW_DATA(Solution,sol);

        if (!om->isInteger()){
            CmplOutput(cout, "Warning: Scip does not show marginals in solution");
             //LocationInfo loc(PositionInfo(POSITION_TYPE_DESCR, "(internal)"));
             //_ctrl->errHandler().error(ERROR_LVL_WARN,_ctrl->printBuffer("Warning: Scip runs only (M)ILP problems, marginals are not available in solution") , loc ) ;
        }

        string probName = StringStore::modelName(string( modp()->data()->cmplFileBase() ))+".cmpl";
        sol->prepareSolutionData(probName, _solverName, _integerRelaxation, _addConForUnusedVar, _data, this);

        generateCmdLine();

        int ret = solve();

        // e.g. Scip was built without support for threads
        if (_threads>1 && (ret!=0 || !FileBase::exists(_instanceSolName))) {
            deleteTmpFiles();
            _ctrl->errHandler().internalError( _ctrl->printBuffer("SCIP cannot solve the model with %d threads%s%s%s, please try it without option -solver-threads", _threads, (_concurrentError.empty() ? "" : " ("), _concurrentError.c_str(), (_concurrentError.empty() ? "" : ")")) );
        }

        PROTO_OUTL("SolverScip: finished solving  and reading solution" << moduleName());

        if (ret==0)
            readSolFile(sol,om);

        deleteTmpFiles();
        PROTO_OUTL("End SolverScip module " << moduleName());
    }
}

/**
 * @brief writes the Scip option file
 */
void SolverScip::writeOptFile(){

    try {
        ofstream  optFile( _instanceCmdName.c_str() ) ;

        // Scip uses less threads, if the memory limit is too low for all of them
        if (_threads>1) {
            optFile << "parallel/minnthreads = 1" << endl;
            optFile << "parallel/maxnthreads = " << _threads << endl;
        }

        for (size_t i=0; i<_solverOpts.size(); i++) {
            optFile << _solverOpts[i].key << " = " << _solverOpts[i].value << endl;
        }
        optFile.close();
    }
    catch (exception& ex) {
        _ctrl->errHandler().internalError( _ctrl->printBuffer("Internal error while writing scip option file >> '%s'", string(ex.what()).c_str() ) ,NULL);
    }
}

/**
  * @brief generates the the solver specific command line for the solver
  */
void SolverScip::generateCmdLine() {
    // file name within a command of Scip, the whole command is quoted for the shell
    auto quoted = [](const string& name) { return (name.find(' ') == string::npos ? name : "\\\"" + name + "\\\""); };

    _threads = max(1, solverThreads());
    _concurrentError = "";
    writeOptFile();
    
    //_solverCmdLine=_solverBinName+" -c \"set load " + _instanceCmdName + "\" ";
    _solverCmdLine="\""+_solverBinName+"\"";
    _solverCmdLine+=" -c \"set load " + quoted(_instanceCmdName) + "\"";
    _solverCmdLine+=" -c \"read "+quoted(_instanceFileName)+"\"";
    _solverCmdLine+=(_threads>1 ? " -c concurrentopt" : " -c optimize");
    _solverCmdLine+=" -c \"write solu "+quoted(_instanceSolName)+"\"";
    _solverCmdLine+=" -c quit  2>&1";

}


/**
 * @brief searches for error messages of Scip in the concurrent mode
 * @param line      output line
 */
void SolverScip::checkSolverOutput(const string& line) {
    if (_threads>1 && _concurrentError.empty()) {
        // format: [<file>:<line>] ERROR: <message>
        size_t pos = line.find("ERROR: ");
        if (pos != string::npos)
            _concurrentError = StringStore::lrTrim(line.substr(pos+7));
        if (!_concurrentError.empty() && _concurrentError.back() == '.')
            _concurrentError.pop_back();
    }
}


/**
 * @brief reads the solver specific solution file
 * @param sol   pointer to Solution object
 * @param om    pointer to ObtModel object
 */
void SolverScip::readSolFile(Solution* sol,  OptModel* om) {

    int nrOfSolutions=0;
    unsigned long lineNr=0;

    string line;

    sol->setStatus("normal");
    sol->setNrOfSolutions(nrOfSolutions);

    SingleSolution solution;

    bool isQP = false;

    if ( om->modelProp().modelType() == OptModel::ModelType::modelTypeMIQP || om->modelProp().modelType() == OptModel::ModelType::modelTypeQP )
        isQP = true;

    LinearModel *lm = (om->nonLinear() ? (LinearModel *)om->getNLModel() : om->getRowModel( isQP ));

    for (unsigned long j=0; j<sol->nrOfVariables(); j++) {
        SolutionElement solElem;
        solElem.setModelElement(sol->modelVariable(j));
        solution.setVariable(solElem);
    }

    try {
        ifstream  solFile( _instanceSolName, ifstream::binary) ;

        if (!solFile.is_open())
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Cannot read solution file '%s'", _instanceSolName.c_str() )  ,NULL);


        while ( getline( solFile, line)  ) {

            line=StringStore::lrTrim(line);
            vector<string> solList;

            lineNr++;
            if (lineNr==1) {
                StringStore::split(line,solList,":");
                solution.setStatus(solList[1]);
                if (  StringStore::contains(StringStore::lrTrim(solList[1]),"optimal"  ) or StringStore::contains(StringStore::lrTrim(solList[1]),"limit reached"  )   ) {
                    nrOfSolutions=1;
                } else {
                    nrOfSolutions=0;
                    break;
                }
                continue;
            }

            if (lineNr==2) {
                StringStore::split(line,solList, ":");
                double objVal;
                if (!StringStore::toDouble(solList[1],objVal))
                    _ctrl->errHandler().internalError("Internal error while reading objective function value from Scip solution file");
                solution.setValue(objVal);
                continue;
            }

            if (lineNr>2) {
                StringStore::split(line,solList);
                string varName=StringStore::lrTrim(solList[0]);
                double activity;
                if (!StringStore::toDouble(solList[1],activity))
                    _ctrl->errHandler().internalError("Internal error while reading var activity value from Scip solution file");

                unsigned long idx=sol->varMpsIdxByName(varName);
                if (idx!=-1) {
                    if (sol->modelVariable(idx)->type()!="C") {
                        activity=round(activity);
                    }

                    solution.variable(idx)->setActivity(activity);
                }
            }
        }

        // Scip doesn't write activities of the constraints
        map<unsigned long, SolutionElement> conElems;
        solution.completeConstraints(om, sol, lm, conElems);

        sol->setSolution(solution);

    }catch (FileException& e) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("%s: solution file '%s'", e.what(), _instanceSolName.c_str()) ,&e);
    }

    sol->setStatus("normal");
    sol->setNrOfSolutions(nrOfSolutions);
}


}
