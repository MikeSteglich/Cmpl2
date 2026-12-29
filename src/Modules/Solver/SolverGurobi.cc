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


#include "SolverGurobi.hh"
#include "../../Control/MainControl.hh"
#include "../../CommonData/Solution.hh"


namespace cmpl
{
/*********** module definition **********/

MODULE_CLASS( solverGurobi, SolverGurobi )



/*********** initialization **********/

/**
     * initialize modul, to call immediately after the constructor.
     * @param ctrl			main object
     * @param data			data object
     * @param name			module name (or alias)
     */
void SolverGurobi::init(MainControl *ctrl, MainData *data, const char *name)
{
    _solverModule="GUROBI";
    _solverVersion = 0;
    Solver::init(ctrl, data, name);
 }


/*********** handling of command line options **********/


/**
     * register command line options options for delivery to this module
     * @param modOptReg		vector to register in
     */
void SolverGurobi::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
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
bool SolverGurobi::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
{
    if (Solver::parseOption(ref, prio, opt))
        return true;

    return false;
}

/**
     * writes usage info for the module to stream
     * @param s				stream to write to
     */
void SolverGurobi::usage(ostream& s)
{
    Solver::usage(s);

}

/**
     * run module function
     */
void SolverGurobi::run()
{
    GET_DATA(OptModel,om);

    if (_solverName=="GUROBI" && !om->exportOnly()  && om->cols().size()>0 ) {
        _ctrl->errHandler().setExecStep("run");


        if (!om->isLinearModel())
            if (om->modelProp().hasConditions())
                _ctrl->errHandler().internalError("Gurobi cannot solve a nonlinear model within Cmpl"  );


        PROTO_OUTL("Start SolverGurobi module " << moduleName());

        setBinFullName();

        PROTO_OUTL("SolverGurobi: writing instance file " << moduleName());
        writeInstanceFile("-mps-format gurobi -mps-format-sos cplex -mps-format-qp cplex ");

        PROTO_OUTL("SolverGurobi: solving instance" << moduleName());

        GET_NEW_DATA(Solution,sol);

        string probName = StringStore::modelName(string( modp()->data()->cmplFileBase() ))+".cmpl";
        sol->prepareSolutionData(probName, _solverName, _integerRelaxation,_addConForUnusedVar, _data,this);

        // Gurobi writes a solution with marginals only as json file
        _instanceSolName = _tmpDir.file("instance.json");
        _solverError = "";
        _solverVersion = 0;
        generateCmdLine();

        int ret = solve();

        PROTO_OUTL("SolverGurobi: finished solving  and reading solution" << moduleName());

        if ((ret!=0 || !FileBase::exists(_instanceSolName)) && om->nonLinear() && _solverVersion>0 && _solverVersion<14)
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Gurobi can solve a general nonlinear model only since version 14, but the installed version is %d. Please use a newer version or -solver scip", _solverVersion));

        if (ret!=0 || !FileBase::exists(_instanceSolName))
            _ctrl->errHandler().internalError(_ctrl->printBuffer("Gurobi has finished without a result: %s", _solverError.empty() ? "please check the output of Gurobi and that the specified program is gurobi_cl" : _solverError.c_str()));

        readSolFile(sol,om);

        deleteTmpFiles();
        PROTO_OUTL("End SolverGurobi module " << moduleName());
    }
}


/**
 * @brief is called for every output line of the solver, keeps the version and the first error message (e.g. about a missing license)
 */
void SolverGurobi::checkSolverOutput(const string& line) {
    string l = StringStore::lrTrim(line);
    if (_solverError.empty() && StringStore::startsWith(StringStore::upperCase(l), "ERROR"))
        _solverError = l;

    // format: Gurobi Optimizer version 14.0.0 build ...
    const string versionText = "Gurobi Optimizer version ";
    if (_solverVersion==0 && StringStore::startsWith(l, versionText))
        _solverVersion = atoi(l.c_str() + versionText.size());
}


/**
  * @brief generates the the solver specific command line for the solver
  */
void SolverGurobi::generateCmdLine() {
    // without a log file, Gurobi would write gurobi.log into the working directory
    _solverArgs = { "LogFile=", "JSONSolDetail=1", "ResultFile=" + _instanceSolName };

    for (size_t i=0; i<_solverOpts.size(); i++)
        addSolverArgs(_solverOpts[i].key + "=" + _solverOpts[i].value);

    _solverArgs.push_back(_instanceFileName);
}


namespace {

/**
 * reads the parts needed from a json text, all errors are thrown as FileException
 */
class JsonReader {
private:
    const string& _s;
    size_t _p;

public:
    JsonReader(const string& s) : _s(s), _p(0)      { }

    /** next char without white spaces / '\0': end of text */
    char peek() {
        while (_p < _s.size() && strchr(" \t\r\n", _s[_p]))
            _p++;
        return (_p < _s.size() ? _s[_p] : '\0');
    }

    /** reads the given char if it is the next one */
    bool take(char c) {
        if (peek() != c)
            return false;
        _p++;
        return true;
    }

    void expect(char c) {
        if (!take(c))
            throw FileException("wrong json format", "");
    }

    /** reads a string (escape sequences are not needed here and only skipped) */
    string readString() {
        expect('"');
        size_t b = _p;
        while (_p < _s.size() && _s[_p] != '"')
            _p += (_s[_p] == '\\' ? 2 : 1);
        if (_p >= _s.size())
            throw FileException("wrong json format", "");
        return _s.substr(b, _p++ - b);
    }

    double readNumber() {
        peek();
        const char *b = _s.c_str() + _p;
        char *e;
        double v = strtod(b, &e);
        if (e == b)
            throw FileException("wrong json format", "");
        _p += e - b;
        return v;
    }

    /** calls func(key) for all elements of an object, func has to read the value */
    template <class F> void readObject(F func) {
        expect('{');
        if (take('}'))
            return;
        do {
            string key = readString();
            expect(':');
            func(key);
        } while (take(','));
        expect('}');
    }

    /** calls func() for all elements of an array, func has to read the value */
    template <class F> void readArray(F func) {
        expect('[');
        if (take(']'))
            return;
        do {
            func();
        } while (take(','));
        expect(']');
    }

    void skipValue() {
        char c = peek();
        if (c == '{')
            readObject([this](const string&) { skipValue(); });
        else if (c == '[')
            readArray([this]() { skipValue(); });
        else if (c == '"')
            readString();
        else if (isalpha((unsigned char)c))
            while (_p < _s.size() && isalpha((unsigned char)_s[_p]))    // true, false, null
                _p++;
        else
            readNumber();
    }
};

/** values of a variable or constraint in the solution file */
struct GurobiElement {
    vector<double> values;          ///< for each solution
    double marginal;
    bool hasMarginal;

    GurobiElement() : marginal(0), hasMarginal(false)   { }
};

}


/**
 * @brief reads the solver specific solution file
 * @param sol   pointer to Solution object
 * @param om    pointer to ObtModel object
 */
void SolverGurobi::readSolFile(Solution* sol,  OptModel* om) {

    int status = 0;
    double objVal = 0;
    vector<double> poolObjVals;
    vector<GurobiElement> vars;
    vector<GurobiElement> cons;     // only linear constraints
    bool isMip = false;

    CmplOutput(cout, "Retrieving solution" );

    try {
        ifstream solFile( _instanceSolName, ifstream::binary);
        if (!solFile.is_open())
            throw FileException("cannot read file", _instanceSolName.c_str());

        stringstream content;
        content << solFile.rdbuf();
        const string text = content.str();
        JsonReader json(text);

        json.readObject([&](const string& part) {
            if (part == "SolutionInfo") {
                json.readObject([&](const string& key) {
                    if (key == "Status")
                        status = (int) json.readNumber();
                    else if (key == "ObjVal")
                        objVal = json.readNumber();
                    else if (key == "PoolNObjVal")
                        json.readArray([&]() { poolObjVals.push_back(json.readNumber()); });
                    else
                        json.skipValue();

                    if (key == "MIPGap" || key == "SolCount")
                        isMip = true;
                });
            }
            else if (part == "Vars" || part == "Constrs") {
                bool isVar = (part == "Vars");
                json.readArray([&]() {
                    GurobiElement e;
                    json.readObject([&](const string& key) {
                        if (key == "X")
                            e.values.insert(e.values.begin(), json.readNumber());
                        else if (key == "PoolNX") {
                            // the first one is the same as X
                            bool first = true;
                            json.readArray([&]() {
                                double v = json.readNumber();
                                if (!first)
                                    e.values.push_back(v);
                                first = false;
                            });
                        }
                        else if (key == "RC" || key == "Pi") {
                            e.marginal = json.readNumber();
                            e.hasMarginal = true;
                        }
                        else
                            json.skipValue();
                    });
                    (isVar ? vars : cons).push_back(e);
                });
            }
            else
                json.skipValue();
        });
    }
    catch (FileException& e) {
        _ctrl->errHandler().internalError(_ctrl->printBuffer("%s: solution file '%s'", e.what(), _instanceSolName.c_str()) ,&e);
    }

    sol->setStatus("normal");

    // 2: optimal, 13: suboptimal, 18: locally optimal; without optimality only the solutions of integer and nonlinear models are feasible
    // (if there is no feasible solution for such a model, then Gurobi doesn't write the variables)
    bool isNL = om->nonLinear();
    unsigned long nrOfSolutions = 0;
    if (!vars.empty() && (isMip || isNL || status == 2 || status == 13 || status == 18))
        nrOfSolutions = (_solutionPool && poolObjVals.size() > 1 ? poolObjVals.size() : 1);
    sol->setNrOfSolutions(nrOfSolutions);
    if (nrOfSolutions == 0) {
        static const map<int, const char *> reasons({ { 3, "infeasible" }, { 4, "infeasible or unbounded" }, { 5, "unbounded" }, { 7, "iteration limit reached" },
                { 8, "node limit reached" }, { 9, "time limit reached" }, { 11, "interrupted" }, { 12, "numerical difficulties" } });
        map<int, const char *>::const_iterator it = reasons.find(status);
        sol->setStatus(it != reasons.end() ? string(it->second) : "status " + to_string(status));
        return;
    }

    if (vars.size() < sol->nrOfVariables())
        _ctrl->errHandler().internalError(_ctrl->printBuffer("Internal error, variables are missing in solution file '%s'", _instanceSolName.c_str()));

    bool isQP = ( om->modelProp().modelType() == OptModel::ModelType::modelTypeMIQP || om->modelProp().modelType() == OptModel::ModelType::modelTypeQP );
    LinearModel *lm = (isNL ? (LinearModel *)om->getNLModel() : om->getRowModel( isQP ));
    vector<bool> quadCon = sol->quadraticConstraints(om, lm);

    // Gurobi delivers no marginals for models with quadratic constraints or nonlinear expressions
    if (sol->hasMarginal() && (isNL || !vars[0].hasMarginal)) {
        sol->setHasMarginal(false);
        CmplOutput(cout, "Warning: Gurobi does not show marginals in solution");
    }

    // Gurobi can treat also a nonlinear model without integer variables as integer model (e.g. because of the function abs)
    bool showInt = (isMip && (!isNL || sol->nrOfIntegerVariables() > 0));

    for (unsigned long s=0; s<nrOfSolutions; s++) {
        SingleSolution solution;
        solution.setValue(s < poolObjVals.size() ? poolObjVals[s] : objVal);
        if (s == 0 && status == 2)
            solution.setStatus(showInt ? "integer optimal solution" : "optimal solution");
        else if (s == 0 && status == 18)
            solution.setStatus("locally optimal solution");
        else
            solution.setStatus(showInt ? "integer feasible solution" : "feasible solution");

        for (unsigned long i=0; i<sol->nrOfVariables(); i++) {
            if (s >= vars[i].values.size())
                _ctrl->errHandler().internalError(_ctrl->printBuffer("Internal error, values are missing in solution file '%s'", _instanceSolName.c_str()));

            SolutionElement e;
            e.setModelElement(sol->modelVariable(i));
            double v = vars[i].values[s];
            e.setActivity(sol->modelVariable(i)->type() != "C" ? round(v) + 0.0 : v);     // no -0
            e.setMarginal(vars[i].marginal);
            solution.setVariable(e);
        }

        // Gurobi delivers only the slack, so all activities are calculated
        map<unsigned long, SolutionElement> none;
        solution.completeConstraints(om, sol, lm, none);

        // the constraints of a nonlinear model are written in another order, but there are also no marginals
        unsigned long conIdx = 0;
        for (size_t i=0; !isNL && i<cons.size(); i++, conIdx++) {
            while (conIdx<quadCon.size() && quadCon[conIdx])
                conIdx++;
            if (conIdx >= sol->nrOfConstraints())
                break;
            solution.constraint(conIdx)->setMarginal(cons[i].marginal);
        }

        sol->setSolution(solution);
    }
}



}
