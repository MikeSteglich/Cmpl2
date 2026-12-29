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


#include "SolverCplex.hh"
#include "../../Control/MainControl.hh"
#include "../../CommonData/Solution.hh"


namespace cmpl
{
/*********** module definition **********/


MODULE_CLASS( solverCplex, SolverCplex )



/*********** initialization **********/

/**
     * initialize modul, to call immediately after the constructor.
     * @param ctrl			main object
     * @param data			data object
     * @param name			module name (or alias)
     */
void SolverCplex::init(MainControl *ctrl, MainData *data, const char *name)
{
    _solverModule="CPLEX";
    Solver::init(ctrl, data, name);
}


/*********** handling of command line options **********/



/**
     * register command line options options for delivery to this module
     * @param modOptReg		vector to register in
     */
void SolverCplex::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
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
bool SolverCplex::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
{
    if (Solver::parseOption(ref, prio, opt))
        return true;

    return false;
}

/**
     * writes usage info for the module to stream
     * @param s				stream to write to
     */
void SolverCplex::usage(ostream& s)
{
    Solver::usage(s);

}

/**
     * run module function
     */
void SolverCplex::run()
{
    GET_DATA(OptModel,om);

    if (_solverName=="CPLEX" && !om->exportOnly()  && om->cols().size()>0 ) {
        _ctrl->errHandler().setExecStep("run");

        if (!om->isLinearModel()  ) {
            if (om->modelProp().hasConditions())
                _ctrl->errHandler().internalError("CPLEX cannot solve a nonlinear model within CMPL"  );
        }


        PROTO_OUTL("Start SolverCplex module " << moduleName());

        setBinFullName();

        PROTO_OUTL("SolverCplex: writing instance file " << moduleName());
        writeInstanceFile("-mps-format cplex");

        PROTO_OUTL("SolverCplex: solving instance" << moduleName());

        GET_NEW_DATA(Solution,sol);

        string probName = StringStore::modelName(string( modp()->data()->cmplFileBase() ))+".cmpl";
        sol->prepareSolutionData(probName, _solverName, _integerRelaxation, _addConForUnusedVar, _data,this);

        // only solutions of integer models can be collected by CPLEX in a solution pool
        _populate = (_solutionPool && sol->nrOfIntegerVariables()>0);
        _solverError = "";
        _noSolution = "";
        _optionProblem = "";
        _optionProblems.clear();
        _modelRead = _optimized = false;
        generateCmdLine(om);

        int ret = solve();

        PROTO_OUTL("SolverCplex: finished solving  and reading solution" << moduleName());

        LocationInfo loc(PositionInfo(POSITION_TYPE_DESCR, "(solver)"));
        for (size_t i=0; i<_optionProblems.size(); i++)
            _ctrl->errHandler().error(ERROR_LVL_WARN, _ctrl->printBuffer("Option for CPLEX is ignored: %s", _optionProblems[i].c_str()), loc);

        // the exit code of CPLEX is 0 also after an error
        if (ret!=0 || !FileBase::exists(_instanceSolName)) {
            if (!_solverError.empty())
                _ctrl->errHandler().internalError(_ctrl->printBuffer("CPLEX has finished with an error: %s", _solverError.c_str()));
            if (ret!=0 || !_optimized)
                _ctrl->errHandler().internalError("CPLEX has finished without a result, please check the output of CPLEX and that the specified program is the interactive optimizer cplex");
        }

        readSolFile(sol,om);

        deleteTmpFiles();
        PROTO_OUTL("End SolverCplex module " << moduleName());
    }
}


static bool endsWith(const string& str, const string& end) {
    return (str.size() >= end.size() && str.compare(str.size() - end.size(), end.size(), end) == 0);
}


/**
 * @brief is called for every output line of the solver, keeps errors and problems with options
 */
void SolverCplex::checkSolverOutput(const string& line) {
    const string prompt = "CPLEX>";
    string l = StringStore::lrTrim(line);
    while (StringStore::startsWith(l, prompt))
        l = StringStore::lrTrim(l.substr(prompt.size()));

    // CPLEX asks again after a wrong option, the empty line behind it in the command file ends this
    if (!_modelRead) {
        _modelRead = (StringStore::startsWith(l, "Problem '") && endsWith(l, "' read."));
    }
    else if (!_optimized) {
        if (endsWith(l, "does not exist.") || StringStore::contains(l, "could not be interpreted.") || StringStore::startsWith(l, "Value can be no "))
            _optionProblem = l;
        else if (endsWith(l, " not changed.") || endsWith(l, "No parameters changed.")) {
            // the last sentence names the option, e.g.: New value for ...: Method for linear optimization not changed.
            size_t pos = l.rfind(": ");
            string option = (pos == string::npos ? l : l.substr(pos + 2));
            _optionProblems.push_back(_optionProblem.empty() ? option : _optionProblem + " " + option);
            _optionProblem = "";
        }
    }

    if (StringStore::startsWith(l, "Solution time ="))
        _optimized = true;

    // reason if there is no solution, e.g. "MIP - Integer infeasible." or "Dual simplex - Unbounded."
    size_t minus = l.find(" - ");
    if (minus != string::npos && (StringStore::contains(l, "nfeasible") || StringStore::contains(l, "nbounded")))
        _noSolution = l.substr(minus + 3);

    // error 1217 (no solution exists) is only the consequence of an infeasible model or of another error
    if (_solverError.empty()) {
        if ((StringStore::startsWith(l, "CPLEX Error") && !StringStore::contains(l, " 1217:")) || l == "No file read.") {
            _solverError = l;
            if (StringStore::contains(l, " 5002:")) {
                if (StringStore::contains(l, "objective is not convex"))
                    _solverError += " Please use -opt cplex optimalitytarget=3 for a global optimal solution or another solver (e.g. -solver scip)";
                else
                    _solverError += " Please use another solver (e.g. -solver scip)";
            }
        }
    }
}


/**
 * @brief file name for the command file, in quotation marks if it contains spaces
 */
string SolverCplex::cmdFileName(const string& name) {
    return (name.find(' ') != string::npos ? "\"" + name + "\"" : name);
}


/**
 * @brief writes the Cplex command file
 * @param om    pointer to OptModel object
 */
void SolverCplex::writeCommandFile( OptModel* om){
    try {
        ofstream  cmdFile( _instanceCmdName.c_str() ) ;

        // no files clone*.log in the working directory (can be changed by an option of the user)
        cmdFile << "set output clonelog -1" << endl << endl;

        cmdFile << "read " << cmdFileName(solverFileName(_instanceFileName)) << endl;

        for (size_t i=0; i<_solverOpts.size(); i++) {
            cmdFile << "set ";
            cmdFile << StringStore::replaceAll(_solverOpts[i].key,"/"," ");
            cmdFile <<  " " + _solverOpts[i].value << endl;
            cmdFile << endl;        // ends the query of CPLEX if the option is wrong
        }

        cmdFile << (_populate ? "populate" : "optimize") << endl;

        cmdFile << "write " << cmdFileName(solverFileName(_instanceSolName));
        cmdFile << ( _solutionPool ? " all" :"");
        cmdFile << endl;

        cmdFile.close();
    }
    catch (exception& ex) {
        _ctrl->errHandler().internalError( _ctrl->printBuffer("Internal error while writing cplex command file >> '%s'", string(ex.what()).c_str() ) ,NULL);
    }
}


/**
  * @brief generates the the solver specific command line for the solver
  * @param om   pointer to OptModel object
  */
void SolverCplex::generateCmdLine(OptModel* om ) {
    writeCommandFile(om);
    _solverArgs = { "-f", solverFileName(_instanceCmdName) };
}

/**
 * @brief reads a key and a val from an Xml string
 * @param valString     Xml string
 * @return
 */
string SolverCplex::readXmlVal(string valString) {
    string ret;
    vector <string> valList;
    StringStore::split(StringStore::lrTrim(valString),valList,"=");
    if (valList.size()==0)
        _ctrl->errHandler().internalError( _ctrl->printBuffer("internal error while reading Cplex solution file: %s", valString.c_str()) ,NULL);
    ret = valList[1];
    StringStore::cleanDoubleQuotes(ret);
    return ret;

}

/**
 * @brief reads the solver specific solution file
 * @param sol   pointer to Solution object
 * @param om    pointer to ObtModel object
 */
void SolverCplex::readSolFile(Solution* sol,  OptModel* om) {

    string line;

    double inf = std::numeric_limits<double>::infinity();

    unsigned long varIdx;
    unsigned long conIdx;

    unsigned long lineNr=0;
    bool headerSection=false;
    bool conSection=false;
    bool varSection=false;

    bool continueReading=true;

    int nrOfSolutions=0;

    // Cplex writes the best solution as incumbent and a second time in the solution pool
    bool incumbentInPool=false;
    vector<double> incumbent;

    SingleSolution* solution = NULL;

    // Cplex writes quadratic constraints separately from the linear ones and without the slack
    LinearModel *lm = NULL;
    vector<bool> quadCon;
    map<unsigned long, SolutionElement> conElems;
    if (om->modelProp().hasVarProd()) {
        lm = om->getRowModel(true);
        quadCon = sol->quadraticConstraints(om, lm);
    }

    // the right hand side of free rows (further objective functions) is -DBL_MAX for Cplex, their activity cannot be calculated from the slack
    for (unsigned long i=0; !lm && i<sol->nrOfConstraints(); i++) {
        if (sol->modelConstraint(i)->type()=="N")
            lm = om->getRowModel(true);
    }

    try {

        ifstream  solFile( _instanceSolName, ifstream::binary) ;

        if (solFile.is_open()) {
            while ( getline( solFile, line) && continueReading ) {

                line=StringStore::lrTrim(line);

                lineNr++;
                if (lineNr==1) {
                    if (!StringStore::startsWith(line,"<?xml"))
                        _ctrl->errHandler().internalError(_ctrl->printBuffer("Wrong file type for file '%s'", _instanceSolName.c_str() )  ,NULL);
                    continue;
                }

                if (lineNr==2 && !StringStore::startsWith(line,"<CPLEXSolution"))
                    _ctrl->errHandler().internalError(_ctrl->printBuffer("Wrong file type for file '%s'", _instanceSolName.c_str() )  ,NULL);

                if (StringStore::startsWith(line,"<CPLEXSolutions"))
                    continue;

                if (StringStore::startsWith(line,"<CPLEXSolution")) {
                    solution = new SingleSolution();

                    varIdx=0;
                    conIdx=0;

                    headerSection=false;
                    conSection=false;
                    varSection=false;

                    continue;
                }

                if (StringStore::startsWith(line,"</CPLEXSolution") && !StringStore::startsWith(line,"</CPLEXSolutions")) {
                    if (lm) {
                        solution->completeConstraints(om, sol, lm, conElems);
                        conElems.clear();

                        // no marginals for quadratic constraints
                        for (unsigned long i=0; i<quadCon.size(); i++) {
                            if (quadCon[i])
                                solution->constraint(i)->setMarginal(std::numeric_limits<double>::quiet_NaN());
                        }
                    }

                    vector<double> values;
                    for (SolutionElement& e : *solution->variables())
                        values.push_back(e.activity());

                    if (nrOfSolutions>0 && !incumbentInPool && values==incumbent) {
                        incumbentInPool=true;
                    }
                    else {
                        if (nrOfSolutions==0)
                            incumbent=values;
                        sol->setSolution(*solution);
                        nrOfSolutions++;
                    }
                    delete solution;
                    solution = NULL;

                    headerSection=false;
                    conSection=false;
                    varSection=false;
                }

                if (StringStore::startsWith(line,"<header")) {

                    headerSection=true;
                    conSection=false;
                    varSection=false;
                    continue;
                }

                if (StringStore::startsWith(line,"<linearConstraints")) {

                    headerSection=false;
                    conSection=true;
                    varSection=false;
                    continue;
                }

                if (StringStore::startsWith(line,"</linearConstraints")) {

                    headerSection=false;
                    conSection=false;
                    varSection=false;
                    continue;
                }

                if (StringStore::startsWith(line,"<variables")) {
                    headerSection=false;
                    conSection=false;
                    varSection=true;
                    continue;
                }

                if (StringStore::startsWith(line,"</variables")) {
                    headerSection=false;
                    conSection=false;
                    varSection=false;
                    continue;
                }

                if (headerSection) {

                    if (StringStore::startsWith(line, "objectiveValue")) {
                        string objValStr=readXmlVal(line);
                        double objVal;
                        if (!StringStore::toDouble(objValStr,objVal))
                            _ctrl->errHandler().internalError("Internal error while reading objective function value from Cplex solution file" ,NULL);

                        solution->setValue(objVal);
                        continue;
                    }

                    if (StringStore::startsWith(line, "solutionStatusString")) {
                        string objStatus=readXmlVal(line);
                        solution->setStatus(objStatus);

                        if (StringStore::contains(objStatus,"infeasible") || StringStore::contains(objStatus,"unbounded") || StringStore::contains(objStatus,"undefined")) {
                            continueReading=false;
                            continue;
                        }
                        continue;
                    }

                }

                if (varSection) {

                    SolutionElement solElem;
                    solElem.setMarginal(0);

                    double activity=0;
                    double marginal=0;

                    int actPos=-1;
                    int margPos=-1;

                    vector<string> varXmlVals;
                    StringStore::split(line,varXmlVals);

                    for (unsigned i=0; i<varXmlVals.size();i++) {
                        if (StringStore::startsWith(varXmlVals[i],"value"))
                            actPos=i;
                        if (StringStore::startsWith(varXmlVals[i],"reducedCost"))
                            margPos=i;
                    }

                    string valStr=readXmlVal(varXmlVals[actPos]);
                    if (!StringStore::toDouble(valStr,activity))
                        _ctrl->errHandler().internalError("Internal error while reading activity from Cplex solution file" ,NULL);
                    solElem.setActivity(activity);

                    // no marginals, if Cplex has treated a nonconvex model as integer model
                    if (margPos<0)
                        sol->setHasMarginal(false);

                    if (sol->hasMarginal() ) {
                        string valStr=readXmlVal(varXmlVals[margPos]);
                        if (!StringStore::toDouble(valStr,marginal))
                            _ctrl->errHandler().internalError("Internal error while reading marginal from Cplex solution file" ,NULL);
                        solElem.setMarginal(marginal);
                    }

                    solElem.setModelElement(sol->modelVariable(varIdx));
                    if (sol->modelVariable(varIdx)->type()!="C") {
                        activity=round(activity) + 0.0;     // no -0
                        solElem.setActivity(activity);
                    }

                    solution->setVariable(solElem);
                    varIdx++;

                    continue;
                }

                if (conSection) {

                    while (conIdx<quadCon.size() && quadCon[conIdx])
                        conIdx++;

                    SolutionElement solElem;
                    solElem.setMarginal(0);
                    solElem.setModelElement(sol->modelConstraint(conIdx));

                    double activity=0;
                    double slack=0;
                    double marginal=0;

                    int actPos=-1;
                    int margPos=-1;

                    vector<string> conXmlVals;
                    StringStore::split(line,conXmlVals);

                    for (unsigned i=0; i<conXmlVals.size();i++) {
                        if (StringStore::startsWith(conXmlVals[i],"slack"))
                            actPos=i;
                        if (StringStore::startsWith(conXmlVals[i],"dual"))
                            margPos=i;
                    }

                    string valStr=readXmlVal(conXmlVals[actPos]);
                    if (!StringStore::toDouble(valStr,slack))
                        _ctrl->errHandler().internalError("Internal error while reading activity from Cplex solution file" ,NULL);

                    if (slack>0) {
                        activity=solElem.upperBound()-slack;
                    } else if (slack<0) {
                        activity=solElem.lowerBound()+slack * -1;
                    } else {
                        if (solElem.upperBound()!=inf) {
                            activity=solElem.upperBound();
                        } else  if (solElem.lowerBound()!=-inf) {
                            activity=solElem.lowerBound();
                        }

                    }

                    solElem.setActivity(activity);

                    // no marginals, if Cplex has treated a nonconvex model as integer model
                    if (margPos<0)
                        sol->setHasMarginal(false);

                    if (sol->hasMarginal() ) {
                        string valStr=readXmlVal(conXmlVals[margPos]);
                        if (!StringStore::toDouble(valStr,marginal))
                            _ctrl->errHandler().internalError("Internal error while reading marginal from Cplex solution file" ,NULL);
                        solElem.setMarginal(marginal);
                    }

                    if (lm) {
                        if (solElem.type()!="N")
                            conElems[conIdx]=solElem;       // free rows are calculated by completeConstraints
                    }
                    else
                        solution->setConstraint(solElem);
                    conIdx++;
                    continue;
                }
            }
            delete solution;    // only if reading was stopped
            sol->setStatus("normal");
        }
        else {
            sol->setStatus(_noSolution.empty() ? "noSolution" : _noSolution);
        }

        }catch (FileException& e) {
            _ctrl->errHandler().internalError(_ctrl->printBuffer("%s: solution file '%s'", e.what(), _instanceSolName.c_str()) ,&e);
        }


    sol->setNrOfSolutions(nrOfSolutions);
}



}
