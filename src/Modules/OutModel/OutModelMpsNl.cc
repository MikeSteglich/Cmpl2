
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



#include <cstdio>
#include <cstdlib>

#include "OutModelMpsNl.hh"
#include "OutModelExtData.hh"
#include "../../Control/MainControl.hh"
#include "../../Control/ModulesConf.hh"


namespace cmpl
{
    /*********** module definition **********/

    // defines the module "writeMpsNl" that is implemented in class "OutModelMpsNl".
    MODULE_CLASS( writeMpsNl, OutModelMpsNl )



    /*********** initialization **********/

    /**
     * initialize modul, to call immediately after the constructor.
     * @param ctrl			main object
     * @param data			data object
     * @param name			module name (or alias)
     */
    void OutModelMpsNl::init(MainControl *ctrl, MainData *data, const char *name)
    {
        ModuleBase::init(ctrl, data, name);

        _mpsFile = NULL;
        _exportOnly = false;

        _integerRelaxation = false;
        _addConForUnusedVar = 1;

        _syntaxStructure = NULL;
        _syntaxElems = NULL;
        _colNames = NULL;
    }

    /**
     * destructor
     */
    OutModelMpsNl::~OutModelMpsNl()
    {
        if (_mpsFile)
            delete _mpsFile;

        if (_syntaxElems)
            delete _syntaxElems;
    }


    /*********** handling of command line options **********/

#define OPTION_OUT_MODEL_MPSNL                      10
#define OPTION_OUT_MODEL_MPSNL_FOR_SOLVER           11
#define OPTION_OUT_MODEL_MPSNL_OBJNAME              20
#define OPTION_OUT_MODEL_MPSNL_ADD_CON_UV           21
#define OPTION_OUT_MODEL_MPSNL_INTEGERRELAXATION    22

    /**
     * register command line options options for delivery to this module
     * @param modOptReg		vector to register in
     */
    void OutModelMpsNl::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
    {
        ModuleBase::regModOptions(modOptReg);

        REG_CMDL_OPTION( OPTION_OUT_MODEL_MPSNL, "mps-nl", 0, 1, CMDL_OPTION_NEG_NO_ARG, true );
        REG_CMDL_OPTION( OPTION_OUT_MODEL_MPSNL_FOR_SOLVER, "mps-nls", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );

        REG_CMDL_OPTION( OPTION_OUT_MODEL_MPSNL_OBJNAME, "obj", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );
        REG_CMDL_OPTION( OPTION_OUT_MODEL_MPSNL_ADD_CON_UV, "add-con-uv", 0, 1, CMDL_OPTION_NEG_NO_ARG, true );
        REG_CMDL_OPTION( OPTION_OUT_MODEL_MPSNL_INTEGERRELAXATION, "int-relax", 0, 0, CMDL_OPTION_NEG_DELIV, false );
    }

    /**
     * parse single option from command line options, this function is called for every delivered option
     * @param ref			reference number of option registration, should be used for discriminate the options
     * @param prio			priority value of option
     * @param opt			option
     * @return				true if option is used by the module
     */
    bool OutModelMpsNl::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
    {
        if (ModuleBase::parseOption(ref, prio, opt))
            return true;

        switch (ref) {
            case OPTION_OUT_MODEL_MPSNL:
            case OPTION_OUT_MODEL_MPSNL_FOR_SOLVER:
                if (_mpsFile) {
                    delete _mpsFile;
                    _mpsFile = NULL;
                }
                if (!(opt->neg())) {
                    _mpsFile = new FileOutput();
                    _mpsFile->setFile(_data, IO_MODE_FILE, (opt->size() > 0 ? &((*opt)[0]) : NULL), IO_FILE_STANDARD_MPS, true);
                    if (opt->size() > 0)
                        _mpsFile->setLocSrc(opt->argPos(0));
                    else
                        _mpsFile->setLocSrc(opt->loc(true));
                }
                if (ref == OPTION_OUT_MODEL_MPSNL)
                    _exportOnly = !(opt->neg());
                return true;

            case OPTION_OUT_MODEL_MPSNL_OBJNAME:
                if (opt->neg())
                    _objName.clear();
                else
                    _objName = (*opt)[0];
                return true;

            case OPTION_OUT_MODEL_MPSNL_ADD_CON_UV:
                if (opt->neg())
                    _addConForUnusedVar = 0;
                else if (opt->size() == 0)
                    _addConForUnusedVar = 1;
                else
                    _addConForUnusedVar = max(0, min(2, (int)opt->argAsInt(0, _ctrl)));
                return true;

            case OPTION_OUT_MODEL_MPSNL_INTEGERRELAXATION:
                _integerRelaxation = true;
                return true;
        }

        return false;
    }

    /**
     * writes usage info for the module to stream
     * @param s				stream to write to
     */
    void OutModelMpsNl::usage(ostream& s)
    {
        ModuleBase::usage(s);

        s << "  -mps-nl [<file>]              export general nonlinear model in Free MPS format with nonlinear expressions (only for Gurobi since version 14) in a file or stdout" << endl;
        s << "  -obj <name>                   name of the objective function to be invoked" << endl;
        s << "  -int-relax                    integer or binary variables are used as continues variables" << endl;
    }



    /*********** module functionality **********/

    /**
     * run module function
     */
    void OutModelMpsNl::run()
    {
        _ctrl->errHandler().setExecStep("run");

        PROTO_OUTL("Start run module " << moduleName());

        if (_mpsFile) {
            // get model data
            _ctrl->errHandler().setExecStep("get model data");
            GET_DATA(OptModel, om);

            if (om->cols().size() == 0)
                _ctrl->errHandler().internalError("Cannot write mps file because no model has been generated");

            GET_DATA(SyntaxElements, se);
            if (se)
                _syntaxStructure = se->getRoot();

            // no special extension data can be handled, so give the error messages for it
            map<int, list<OutModelExtDataBase::Info> > mki;
            OutModelExtDataBase::getInfo(this, mki);

            _ctrl->errHandler().setExecStep("write mps file");
            writeModel(om);
            delete _mpsFile;
            _mpsFile = NULL;

            if (_exportOnly)
                om->setExportOnly(true);
        }

        PROTO_OUTL("End run module " << moduleName());
    }

    /**
     * write generated model to file
     * @param om			generated model
     */
    void OutModelMpsNl::writeModel(OptModel *om)
    {
        try {
            PROTO_OUTL("write model to file '" << _mpsFile->fileNameReplaced() << "'");
            CmplOutput(cout, "Writing model instance to Free-MPS file with nonlinear expressions > " + _mpsFile->fileNameReplaced());

            // write to buffer first, to get no incomplete file in case of an error
            ostringstream buf;
            writeModel(om, buf);

            ostream *ostr = _mpsFile->open();
            (*ostr) << buf.str();
            _mpsFile->close();
        }
        catch (NonLinearModelException& e) {
            OptCon *oc = dynamic_cast<OptCon *>(om->rows().getElem(e.idRow()));
            const SyntaxElement *sep = (oc ? syntaxElement(oc->syntaxElem()) : NULL);
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("%s: at row %ld", e.what(), e.idRow()), (sep ? sep->loc() : _mpsFile->locSrc()));
        }
        catch (ExpressionException& e) {
            const SyntaxElement *sep = syntaxElement(e.syntaxElem);
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, e.what(), (sep ? sep->loc() : _mpsFile->locSrc()));
        }
        catch (FileException& e) {
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("%s: write model to file '%s'", e.what(), e.filename().c_str()), _mpsFile->locSrc());
        }
        catch (exception& ex) {
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, "write model as mps file error", _mpsFile->locSrc(), &ex);
        }
    }

    /**
     * write generated model to stream
     * @param om			generated model
     * @param ostr			output to this stream
     */
    void OutModelMpsNl::writeModel(OptModel *om, ostream& ostr)
    {
        PROTO_OUTL("get non-linear model");
        unsigned long colCnt = om->cols().size();
        unsigned long rowCnt = om->rows().size();
        NLModel *nm = om->getNLModel();
        const char *mode = nm->mode();

        StringStore *sstore = modp()->data()->globStrings();
        _colNames = om->colNames(sstore, 0, '_', 100);
        string *rowNames = om->rowNames(sstore, 0, '_', 100);

        _auxVars.clear();
        _nlCons.clear();
        _absCons.clear();

        // search objective
        bool hasObj = false;
        unsigned long objIdx = 0;
        for (unsigned long i = 0; i < rowCnt && !hasObj; i++) {
            if ((mode[i] == '+' || mode[i] == '-' || mode[i] == 'N') && (_objName.empty() || rowNames[i] == _objName)) {
                hasObj = true;
                objIdx = i;
                om->setObjIdx(i);
                om->setObjName(rowNames[i]);
                om->setObjSense(mode[i] == '+' ? "max" : "min");
            }
        }

        if (!_objName.empty() && !hasObj)
            _ctrl->errHandler().internalError(("Unknown objective function >" + _objName).c_str());

        const string objRow = (hasObj ? rowNames[objIdx] : "__obj");

        // split rows in linear and non-linear ones; other objectives than the selected one are omitted
        vector<unsigned long> linRows;
        for (unsigned long i = 0; i < rowCnt; i++) {
            if (mode[i] == 'L' || mode[i] == 'G' || mode[i] == 'E') {
                const NLModel::Row& row = nm->row(i);
                if (row.terms.empty())
                    linRows.push_back(i);
                else
                    _nlCons.emplace_back(rowNames[i], mode[i], (row.constant == 0 ? 0 : -row.constant), rowExpr(row, true, false));
            }
        }

        bool objNL = (hasObj && !nm->row(objIdx).terms.empty());
        Node objExpr = (objNL ? rowExpr(nm->row(objIdx), false, true) : num(0));

        // coefficients by column
        vector<vector<pair<unsigned long, realType> > > coeffs(colCnt);
        if (hasObj) {
            for (auto& c : nm->row(objIdx).lin)
                coeffs[c.first - 1].emplace_back(objIdx, c.second);
        }
        for (unsigned long r : linRows) {
            for (auto& c : nm->row(r).lin)
                coeffs[c.first - 1].emplace_back(r, c.second);
        }

        // columns to write: continuous variables first, then the integer ones (the solver delivers the solution in this order)
        vector<unsigned long> cols;
        unsigned long contCnt = 0;
        for (int step = 0; step < 2; step++) {
            for (unsigned long i = 0; i < colCnt; i++) {
                OptVar *ov = dynamic_cast<OptVar *>(om->cols()[i]);
                if (!ov)
                    continue;

                bool fixed = (_addConForUnusedVar && ov->usedByCon() <= (_addConForUnusedVar == 2 ? 0 : -1));
                if (step == 0 ? fixed || (ov->usedByCon() == 1 && !ov->intVar()) : ov->usedByCon() == 1 && ov->intVar())
                    cols.push_back(i);
            }
            if (step == 0)
                contCnt = cols.size();
        }

        // header and rows
        PROTO_OUTL("write mps");
        ostr << "* CMPL - Free-MPS with nonlinear expressions - Export\n";
        ostr << "NAME " << modp()->data()->cmplFileBase() << '\n';
        if (hasObj)
            ostr << "* OBJNAME " << objRow << '\n';
        ostr << "OBJSENSE\n    " << (hasObj && mode[objIdx] == '+' ? "MAX" : "MIN") << '\n';

        ostr << "ROWS\n N " << objRow << '\n';
        for (unsigned long r : linRows)
            ostr << ' ' << mode[r] << ' ' << rowNames[r] << '\n';

        // columns
        ostr << "COLUMNS\n";
        for (unsigned long i = 0; i < cols.size(); i++) {
            if (i == contCnt && !_integerRelaxation)
                ostr << " GVANF 'MARKER' 'INTORG'\n";

            bool written = false;
            for (auto& c : coeffs[cols[i]]) {
                if (c.second != 0) {
                    ostr << ' ' << _colNames[cols[i]] << ' ' << rowNames[c.first] << ' ' << numStr(c.second) << '\n';
                    written = true;
                }
            }
            if (!written)
                ostr << ' ' << _colNames[cols[i]] << ' ' << objRow << " 0\n";
        }
        if (contCnt < cols.size() && !_integerRelaxation)
            ostr << " GVEND 'MARKER' 'INTEND'\n";

        for (AuxVar& v : _auxVars)
            ostr << ' ' << v.name << ' ' << objRow << " 0\n";

        // right hand sides, the constant term of the objective has to be negated as well
        ostr << "RHS\n";
        if (hasObj && !objNL && nm->row(objIdx).constant != 0)
            ostr << " RHS " << objRow << ' ' << numStr(-nm->row(objIdx).constant) << '\n';
        for (unsigned long r : linRows) {
            if (nm->row(r).constant != 0)
                ostr << " RHS " << rowNames[r] << ' ' << numStr(-nm->row(r).constant) << '\n';
        }

        // bounds
        ostr << "BOUNDS\n";
        for (unsigned long i : cols) {
            OptVar *ov = dynamic_cast<OptVar *>(om->cols()[i]);
            if (ov->usedByCon() != 1) {
                // otherwise unused variable: fix it to the same value as with the pseudo constraint in the MPS format
                LinearModel::Coefficient fv(ov);
                realType v = (fv.iCoeff ? (realType)fv.iCoeff : fv.rCoeff);
                writeBounds(ostr, _colNames[i], &v, &v);
            }
            else {
                CmplVal& lb = ov->lowBound();
                CmplVal& ub = ov->uppBound();
                bool hl = (lb && lb.t != TP_INFINITE);
                bool hu = (ub && ub.t != TP_INFINITE);
                realType l = (hl ? lb.numAsReal() : 0);
                realType u = (hu ? ub.numAsReal() : 0);
                writeBounds(ostr, _colNames[i], (hl ? &l : NULL), (hu ? &u : NULL));
            }
        }
        for (AuxVar& v : _auxVars)
            writeBounds(ostr, v.name, (v.bounded ? &v.lb : NULL), (v.bounded ? &v.ub : NULL));

        // non-linear parts
        if (objNL) {
            ostr << "NLOBJ\n";
            writeTree(ostr, objExpr);
        }

        if (!_nlCons.empty()) {
            ostr << "NLCONS\n";
            for (NLCon& c : _nlCons) {
                ostr << ' ' << c.name << ' ' << c.mode << ' ' << numStr(c.rhs) << '\n';
                writeTree(ostr, c.expr);
            }
        }

        if (!_absCons.empty()) {
            ostr << "GENCONS\n";
            for (auto& c : _absCons)
                ostr << " ABS __abs[" << c.first << "]\n " << c.first << "\n " << c.second << '\n';
        }

        ostr << "ENDATA\n";
    }

    /**
     * write bounds of a variable
     * @param ostr          output to this stream
     * @param name          name of the variable
     * @param lb            lower bound / NULL: none
     * @param ub            upper bound / NULL: none
     */
    void OutModelMpsNl::writeBounds(ostream& ostr, const string& name, const realType *lb, const realType *ub)
    {
        if (!lb && !ub) {
            ostr << " FR BOUND " << name << '\n';
        }
        else if (lb && ub && *lb == *ub) {
            ostr << " FX BOUND " << name << ' ' << numStr(*lb) << '\n';
        }
        else {
            // always write both, because the default of a missing one depends on the type of the variable and the other bound
            if (lb)
                ostr << " LO BOUND " << name << ' ' << numStr(*lb) << '\n';
            else
                ostr << " MI BOUND " << name << '\n';

            if (ub)
                ostr << " UP BOUND " << name << ' ' << numStr(*ub) << '\n';
            else
                ostr << " PL BOUND " << name << '\n';
        }
    }

    /**
     * write expression tree
     * @param ostr          output to this stream
     * @param n             root node
     */
    void OutModelMpsNl::writeTree(ostream& ostr, const Node& n)
    {
        long cnt = 0;
        writeNode(ostr, n, -1, cnt);
    }

    /**
     * write node of an expression tree and all nodes below
     * @param ostr          output to this stream
     * @param n             node
     * @param parent        number of the parent node / -1: root
     * @param cnt           count of nodes already written
     */
    void OutModelMpsNl::writeNode(ostream& ostr, const Node& n, long parent, long& cnt)
    {
        long no = cnt++;
        ostr << "    " << n.oper << ' ' << n.data << ' ' << parent << '\n';
        for (const Node& a : n.args)
            writeNode(ostr, a, no, cnt);
    }

    /**
     * get expression for a row
     * @param row           row
     * @param lin           include linear part
     * @param constant      include constant term
     */
    OutModelMpsNl::Node OutModelMpsNl::rowExpr(const NLModel::Row& row, bool lin, bool constant)
    {
        vector<Node> parts;

        for (const NLModel::Term& t : row.terms)
            parts.push_back(product(t.factor, expr(t.expr)));

        if (lin) {
            for (auto& c : row.lin) {
                if (c.second != 0)
                    parts.push_back(product(c.second, var(_colNames[c.first - 1])));
            }
        }

        if (constant && row.constant != 0)
            parts.push_back(num(row.constant));

        return sum(parts);
    }

    /**
     * get expression
     * @param v             formula, optimization variable or number
     */
    OutModelMpsNl::Node OutModelMpsNl::expr(const CmplVal& v)
    {
        if (v.t == TP_FORMULA)
            return expr(v.valFormula());
        else if (v.t == TP_OPT_VAR)
            return var(_colNames[v.optVar()->id() - 1]);
        else
            return num(v.numAsReal());
    }

    /**
     * get expression
     * @param f             formula
     */
    OutModelMpsNl::Node OutModelMpsNl::expr(const ValFormula *f)
    {
        const ValFormulaNonLinear *nl = dynamic_cast<const ValFormulaNonLinear *>(f);
        if (nl)
            return exprNonLinear(nl);

        if (dynamic_cast<const ValFormulaVarProd *>(f)) {
            // part 0 is the numeric factor, all others are the variables
            ValFormula *vf = const_cast<ValFormula *>(f);
            realType fact = vf->getPart(0)->numAsReal(1);

            vector<Node> args;
            if (fact != 1)
                args.push_back(num(fact));
            for (unsigned i = 1; i < vf->partCount(); i++)
                args.push_back(expr(*(vf->getPart(i))));

            return (args.size() == 1 ? args[0] : Node("MULTIPLY", args));
        }

        // linear combination or single variable with factor
        NLModel::Row row;
        if (!f->splitNL(row, 1))
            throw ExpressionException("logical or conditional expression is not supported within a nonlinear expression", f->syntaxElem());

        return rowExpr(row, true, true);
    }

    /**
     * get expression for general non-linear formula
     * @param f             formula
     */
    OutModelMpsNl::Node OutModelMpsNl::exprNonLinear(const ValFormulaNonLinear *f)
    {
        vector<Node> args;
        for (const CmplVal& a : f->args())
            args.push_back(expr(a));

        const realType pi = ::acos((realType)-1);

        switch (f->oper()) {
            case ValFormulaNonLinear::operAdd:      return sum(args);
            case ValFormulaNonLinear::operMul:      return (args.size() == 1 ? args[0] : Node("MULTIPLY", args));
            case ValFormulaNonLinear::operNeg:      return Node("UMINUS", args);
            case ValFormulaNonLinear::operDiv:      return Node("DIVIDE", args);

            case ValFormulaNonLinear::operPow:
                // Gurobi needs a constant as base or exponent, so x^y = exp(y * ln(x))
                if (args[0].oper != "CONSTANT" && args[1].oper != "CONSTANT")
                    return Node("EXP", { Node("MULTIPLY", { args[1], Node("LOG", { args[0] }) }) });
                return Node("POW", args);

            case ValFormulaNonLinear::funcSqrt:     return Node("SQRT", args);
            case ValFormulaNonLinear::funcExp:      return Node("EXP", args);
            case ValFormulaNonLinear::funcLn:       return Node("LOG", args);
            case ValFormulaNonLinear::funcLg:       return Node("LOG10", args);
            case ValFormulaNonLinear::funcLd:       return Node("LOG2", args);
            case ValFormulaNonLinear::funcSin:      return Node("SIN", args);
            case ValFormulaNonLinear::funcCos:      return Node("COS", args);
            case ValFormulaNonLinear::funcTan:      return Node("TAN", args);
            case ValFormulaNonLinear::funcTanh:     return Node("TANH", args);

            case ValFormulaNonLinear::funcSinh:
            case ValFormulaNonLinear::funcCosh:
                // sinh(x) = 0.5 * (exp(x) - exp(-x)), cosh(x) = 0.5 * (exp(x) + exp(-x))
                return product(0.5, Node((f->oper() == ValFormulaNonLinear::funcSinh ? "MINUS" : "PLUS"),
                                         { Node("EXP", args), Node("EXP", { Node("UMINUS", args) }) }));

            // inverse functions: y = asin(x) is sin(y) = x with y within the range of the function
            case ValFormulaNonLinear::funcAsin:
                {
                    Node y = addAuxVar(true, -pi / 2, pi / 2);
                    addAuxCon(Node("SIN", { y }), args[0]);
                    return y;
                }

            case ValFormulaNonLinear::funcAcos:
                {
                    Node y = addAuxVar(true, 0, pi);
                    addAuxCon(Node("COS", { y }), args[0]);
                    return y;
                }

            case ValFormulaNonLinear::funcAtan:
                {
                    Node y = addAuxVar(true, -pi / 2, pi / 2);
                    // sin(y) = x / sqrt(1 + x^2), because Gurobi can have problems with the poles of tan(y) = x at the bounds
                    addAuxCon(Node("SIN", { y }), Node("DIVIDE", { args[0], Node("SQRT", { Node("PLUS", { num(1), Node("SQUARE", args) }) }) }));
                    return y;
                }

            case ValFormulaNonLinear::funcAbs:
                {
                    // own constraint type of Gurobi, it is only for variables
                    // (sqrt(x^2) would be possible within the expression, but it is inexact near 0)
                    Node x = args[0];
                    if (x.oper != "VARIABLE") {
                        x = addAuxVar(false);
                        addAuxCon(x, args[0]);
                    }
                    Node y = addAuxVar(false);
                    _absCons.emplace_back(y.data, x.data);
                    return y;
                }
        }

        throw ExpressionException(_ctrl->printBuffer("function %s with optimization variables is not supported", ValFormulaNonLinear::operName(f->oper())), f->syntaxElem());
    }

    /**
     * add a variable
     * @param bounded       variable has bounds
     * @param lb            lower bound
     * @param ub            upper bound
     * @return              variable as expression
     */
    OutModelMpsNl::Node OutModelMpsNl::addAuxVar(bool bounded, realType lb, realType ub)
    {
        AuxVar v;
        v.name = "__nlv[" + to_string(_auxVars.size() + 1) + "]";
        v.bounded = bounded;
        v.lb = lb;
        v.ub = ub;
        _auxVars.push_back(v);
        return var(v.name);
    }

    /**
     * add the constraint that two expressions are equal
     */
    void OutModelMpsNl::addAuxCon(const Node& e1, const Node& e2)
    {
        string name = "__nlc[" + to_string(_auxVars.size()) + "]";
        _nlCons.emplace_back(name, 'E', 0, Node("MINUS", { e1, e2 }));
    }

    /**
     * get number as string, as short as possible but without loss of precision
     * @param n             number
     */
    string OutModelMpsNl::numStr(realType n)
    {
        char buf[40];
        for (int prec = 15; prec <= 17; prec++) {
            snprintf(buf, sizeof(buf), "%.*g", prec, (double)n);
            if (strtod(buf, NULL) == (double)n)
                break;
        }
        return string(buf);
    }

    /**
     * get the syntax element for a given id
     * @param id            id of syntax element
     * @return              syntax element
     */
    const SyntaxElement *OutModelMpsNl::syntaxElement(unsigned id)
    {
        if (!_syntaxStructure)
            return NULL;

        if (!_syntaxElems) {
            _syntaxElems = new map<unsigned, const SyntaxElement *>();
            _syntaxStructure->fillMap(_syntaxElems);
        }

        auto it = _syntaxElems->find(id);
        return (it != _syntaxElems->end() ? it->second : NULL);
    }
}
