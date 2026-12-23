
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
#include <cstdio>
#include <cstdlib>
#include <fstream>

#include "OutModelNl.hh"
#include "OutModelExtData.hh"
#include "../../Control/MainControl.hh"
#include "../../Control/ModulesConf.hh"


// operation codes of the .nl format
#define NL_OP_PLUS          0
#define NL_OP_MULT          2
#define NL_OP_DIV           3
#define NL_OP_POW           5
#define NL_OP_ABS           15
#define NL_OP_NEG           16
#define NL_OP_TANH          37
#define NL_OP_TAN           38
#define NL_OP_SQRT          39
#define NL_OP_SINH          40
#define NL_OP_SIN           41
#define NL_OP_LOG10         42
#define NL_OP_LOG           43
#define NL_OP_EXP           44
#define NL_OP_COSH          45
#define NL_OP_COS           46
#define NL_OP_ATAN          49
#define NL_OP_ASIN          51
#define NL_OP_ACOS          53
#define NL_OP_SUM           54


namespace cmpl
{
    /*********** module definition **********/

    // defines the module "writeNl" that is implemented in class "OutModelNl".
    MODULE_CLASS( writeNl, OutModelNl )



    /*********** initialization **********/

    /**
     * initialize modul, to call immediately after the constructor.
     * @param ctrl			main object
     * @param data			data object
     * @param name			module name (or alias)
     */
    void OutModelNl::init(MainControl *ctrl, MainData *data, const char *name)
    {
        ModuleBase::init(ctrl, data, name);

        _nlFile = NULL;
        _exportOnly = false;
        _writeNames = false;
        _formatFunctions = FormatFunctionsAll;

        _integerRelaxation = false;
        _addConForUnusedVar = 1;

        _syntaxStructure = NULL;
        _syntaxElems = NULL;
    }

    /**
     * destructor
     */
    OutModelNl::~OutModelNl()
    {
        if (_nlFile)
            delete _nlFile;

        if (_syntaxElems)
            delete _syntaxElems;
    }


    /*********** handling of command line options **********/

#define OPTION_OUT_MODEL_NL                     10
#define OPTION_OUT_MODEL_NL_FOR_SOLVER          11
#define OPTION_OUT_MODEL_NL_NAMES               12
#define OPTION_OUT_MODEL_NL_FORMAT              13
#define OPTION_OUT_MODEL_NL_OBJNAME             20
#define OPTION_OUT_MODEL_NL_ADD_CON_UV          21
#define OPTION_OUT_MODEL_NL_INTEGERRELAXATION   22

    /**
     * register command line options options for delivery to this module
     * @param modOptReg		vector to register in
     */
    void OutModelNl::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
    {
        ModuleBase::regModOptions(modOptReg);

        REG_CMDL_OPTION( OPTION_OUT_MODEL_NL, "nl", 0, 1, CMDL_OPTION_NEG_NO_ARG, true );
        REG_CMDL_OPTION( OPTION_OUT_MODEL_NL_FOR_SOLVER, "nls", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );
        REG_CMDL_OPTION( OPTION_OUT_MODEL_NL_NAMES, "nl-names", 0, 0, CMDL_OPTION_NEG_DELIV, true );
        REG_CMDL_OPTION( OPTION_OUT_MODEL_NL_FORMAT, "nl-format", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );

        REG_CMDL_OPTION( OPTION_OUT_MODEL_NL_OBJNAME, "obj", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );
        REG_CMDL_OPTION( OPTION_OUT_MODEL_NL_ADD_CON_UV, "add-con-uv", 0, 1, CMDL_OPTION_NEG_NO_ARG, true );
        REG_CMDL_OPTION( OPTION_OUT_MODEL_NL_INTEGERRELAXATION, "int-relax", 0, 0, CMDL_OPTION_NEG_DELIV, false );
    }

    /**
     * parse single option from command line options, this function is called for every delivered option
     * @param ref			reference number of option registration, should be used for discriminate the options
     * @param prio			priority value of option
     * @param opt			option
     * @return				true if option is used by the module
     */
    bool OutModelNl::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
    {
        if (ModuleBase::parseOption(ref, prio, opt))
            return true;

        switch (ref) {
            case OPTION_OUT_MODEL_NL:
            case OPTION_OUT_MODEL_NL_FOR_SOLVER:
                if (_nlFile) {
                    delete _nlFile;
                    _nlFile = NULL;
                }
                if (!(opt->neg())) {
                    _nlFile = new FileOutput();
                    _nlFile->setFile(_data, IO_MODE_FILE, (opt->size() > 0 ? &((*opt)[0]) : NULL), IO_FILE_STANDARD_NL, true);
                    if (opt->size() > 0)
                        _nlFile->setLocSrc(opt->argPos(0));
                    else
                        _nlFile->setLocSrc(opt->loc(true));
                }
                if (ref == OPTION_OUT_MODEL_NL)
                    _exportOnly = !(opt->neg());
                else
                    _writeNames = true;
                return true;

            case OPTION_OUT_MODEL_NL_NAMES:
                _writeNames = !(opt->neg());
                return true;

            case OPTION_OUT_MODEL_NL_FORMAT:
                {
                    string name = (opt->neg() ? "all" : StringStore::lowerCase((*opt)[0]));
                    if (name == "all") {
                        _formatFunctions = FormatFunctionsAll;
                    }
                    else if (name == "scip") {
                        _formatFunctions = FormatFunctionsScip;
                    }
                    else {
                        _ctrl->errHandler().error(ERROR_LVL_EASY, "invalid name for format of nl file", opt->loc(true));
                        _formatFunctions = FormatFunctionsAll;
                    }
                }
                return true;

            case OPTION_OUT_MODEL_NL_OBJNAME:
                if (opt->neg())
                    _objName.clear();
                else
                    _objName = (*opt)[0];
                return true;

            case OPTION_OUT_MODEL_NL_ADD_CON_UV:
                if (opt->neg())
                    _addConForUnusedVar = 0;
                else if (opt->size() == 0)
                    _addConForUnusedVar = 1;
                else
                    _addConForUnusedVar = max(0, min(2, (int)opt->argAsInt(0, _ctrl)));
                return true;

            case OPTION_OUT_MODEL_NL_INTEGERRELAXATION:
                _integerRelaxation = true;
                return true;
        }

        return false;
    }

    /**
     * writes usage info for the module to stream
     * @param s				stream to write to
     */
    void OutModelNl::usage(ostream& s)
    {
        ModuleBase::usage(s);

        s << "  -nl [<file>]                  export model in AMPL .nl format (also for general nonlinear models) in a file or stdout" << endl;
        s << "  -nl-names                     write also the names of the variables (file .col) and of the constraints and the objective (file .row)" << endl;
        s << "  -nl-format <name>             use only functions known by a solver (one of: all, scip)" << endl;
        s << "  -obj <name>                   name of the objective function to be invoked" << endl;
        s << "  -int-relax                    integer or binary variables are used as continues variables" << endl;
    }



    /*********** module functionality **********/

    /**
     * run module function
     */
    void OutModelNl::run()
    {
        _ctrl->errHandler().setExecStep("run");

        PROTO_OUTL("Start run module " << moduleName());

        if (_nlFile) {
            // get model data
            _ctrl->errHandler().setExecStep("get model data");
            GET_DATA(OptModel, om);

            if (om->cols().size() == 0)
                _ctrl->errHandler().internalError("Cannot write nl file because no model has been generated");

            GET_DATA(SyntaxElements, se);
            if (se)
                _syntaxStructure = se->getRoot();

            // no special extension data can be handled, so give the error messages for it
            map<int, list<OutModelExtDataBase::Info> > mki;
            OutModelExtDataBase::getInfo(this, mki);

            _ctrl->errHandler().setExecStep("write nl file");
            writeModel(om);
            delete _nlFile;
            _nlFile = NULL;

            if (_exportOnly)
                om->setExportOnly(true);
        }

        PROTO_OUTL("End run module " << moduleName());
    }

    /**
     * write generated model to file
     * @param om			generated model
     */
    void OutModelNl::writeModel(OptModel *om)
    {
        try {
            PROTO_OUTL("write model to file '" << _nlFile->fileNameReplaced() << "'");
            CmplOutput(cout, "Writing model instance to nl file > " + _nlFile->fileNameReplaced());

            // write to buffer first, to get no incomplete file in case of an error
            ostringstream buf;
            vector<string> names[2];
            writeModel(om, buf, names);

            ostream *ostr = _nlFile->open();
            (*ostr) << buf.str();
            _nlFile->close();

            if (_writeNames) {
                writeNameFile(".col", names[0]);
                writeNameFile(".row", names[1]);
            }
        }
        catch (NonLinearModelException& e) {
            OptCon *oc = dynamic_cast<OptCon *>(om->rows().getElem(e.idRow()));
            const SyntaxElement *sep = (oc ? syntaxElement(oc->syntaxElem()) : NULL);
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("%s: at row %ld", e.what(), e.idRow()), (sep ? sep->loc() : _nlFile->locSrc()));
        }
        catch (FunctionException& e) {
            const SyntaxElement *sep = syntaxElement(e.syntaxElem);
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, e.what(), (sep ? sep->loc() : _nlFile->locSrc()));
        }
        catch (FileException& e) {
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("%s: write model to file '%s'", e.what(), e.filename().c_str()), _nlFile->locSrc());
        }
        catch (exception& ex) {
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, "write model as nl file error", _nlFile->locSrc(), &ex);
        }
    }

    /**
     * write file with names
     * @param ext           extension of the file
     * @param names         names to write
     */
    void OutModelNl::writeNameFile(const char *ext, vector<string>& names)
    {
        string fn = _nlFile->fileNameReplaced();
        if (fn.size() > 3 && fn.substr(fn.size() - 3) == ".nl")
            fn.erase(fn.size() - 3);
        fn += ext;

        ofstream nf(fn.c_str(), ios::out | ios::trunc);
        for (string& n : names)
            nf << n << '\n';
        nf.close();

        if (!nf)
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("cannot write name file '%s'", fn.c_str()), _nlFile->locSrc());
    }

    /**
     * write generated model to stream
     * @param om			generated model
     * @param ostr			output to this stream
     * @param names         return names of variables and rows in the order used in the file
     */
    void OutModelNl::writeModel(OptModel *om, ostream& ostr, vector<string> (&names)[2])
    {
        PROTO_OUTL("get non-linear model");
        unsigned long colCnt = om->cols().size();
        unsigned long rowCnt = om->rows().size();
        NLModel *nm = om->getNLModel();
        const char *mode = nm->mode();

        StringStore *sstore = modp()->data()->globStrings();
        string *colNames = om->colNames(sstore, 0, '_', 100);
        string *rowNames = om->rowNames(sstore, 0, '_', 100);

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

        // columns to write
        vector<Col> cols;
        vector<long> colPos(colCnt, -1);
        for (unsigned long i = 0; i < colCnt; i++) {
            OptVar *ov = dynamic_cast<OptVar *>(om->cols()[i]);
            if (ov && (ov->usedByCon() == 1 || (_addConForUnusedVar && ov->usedByCon() <= (_addConForUnusedVar == 2 ? 0 : -1)))) {
                colPos[i] = cols.size();
                cols.emplace_back(i, ov, ov->intVar() && !_integerRelaxation);
            }
        }

        // rows to write, non-linear constraints first; other objectives than the selected one are omitted
        vector<unsigned long> rows;
        unsigned long rowCntNL = 0;
        for (int step = 0; step < 2; step++) {
            for (unsigned long i = 0; i < rowCnt; i++) {
                if ((mode[i] == 'L' || mode[i] == 'G' || mode[i] == 'E') && nm->row(i).terms.empty() == (step == 1))
                    rows.push_back(i);
            }
            if (step == 0)
                rowCntNL = rows.size();
        }

        // columns by row, for non-linear terms with linear coefficient 0 (first element is for the objective)
        vector<map<unsigned long, realType>> rowCols(rows.size() + 1);
        unsigned long jacCnt = 0, eqCnt = 0;
        for (unsigned long r = 0; r <= rows.size(); r++) {
            if (r == 0 && !hasObj)
                continue;

            unsigned long ri = (r == 0 ? objIdx : rows[r-1]);
            const NLModel::Row& row = nm->row(ri);
            map<unsigned long, realType>& rc = rowCols[r];

            for (auto& c : row.lin) {
                if (c.second != 0)
                    rc[c.first - 1] = c.second;
            }

            for (const NLModel::Term& t : row.terms) {
                set<OptVar *> vars;
                t.expr->collectVars(vars);
                for (OptVar *v : vars) {
                    rc.emplace(v->id() - 1, 0);
                    Col& c = cols[colPos[v->id() - 1]];
                    if (r == 0)
                        c.nlObj = true;
                    else
                        c.nlCon = true;
                }
            }

            if (r > 0) {
                jacCnt += rc.size();
                for (auto& c : rc)
                    cols[colPos[c.first]].jacCnt++;
                if (mode[ri] == 'E')
                    eqCnt++;
            }
        }

        // order of the columns
        stable_sort(cols.begin(), cols.end(), [](const Col& a, const Col& b) { return a.group() < b.group(); });

        unsigned long gc[9] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        _colNo.assign(colCnt, 0);
        for (unsigned long i = 0; i < cols.size(); i++) {
            _colNo[cols[i].idx] = i;
            gc[cols[i].group()]++;
            names[0].push_back(colNames[cols[i].idx]);
        }

        for (unsigned long r : rows)
            names[1].push_back(rowNames[r]);
        if (hasObj)
            names[1].push_back(rowNames[objIdx]);

        // header; numbers of non-linear variables in constraints and objective are cumulative
        PROTO_OUTL("write nl");
        unsigned long nlvb = gc[0] + gc[1];
        unsigned long nlvc = nlvb + gc[2] + gc[3];
        unsigned long nlvo = (gc[4] + gc[5] ? nlvc + gc[4] + gc[5] : nlvb);

        ostr << "g3 1 1 0\t# CMPL - nl - Export\n";
        ostr << ' ' << cols.size() << ' ' << rows.size() << ' ' << (hasObj ? 1 : 0) << " 0 " << eqCnt << "\t# vars, constraints, objectives, ranges, eqns\n";
        ostr << ' ' << rowCntNL << ' ' << (hasObj && !nm->row(objIdx).terms.empty() ? 1 : 0) << "\t# nonlinear constraints, objectives\n";
        ostr << " 0 0\t# network constraints: nonlinear, linear\n";
        ostr << ' ' << nlvc << ' ' << nlvo << ' ' << nlvb << "\t# nonlinear vars in constraints, objectives, both\n";
        ostr << " 0 0 0 1\t# linear network variables; functions; arith, flags\n";
        ostr << ' ' << gc[7] << ' ' << gc[8] << ' ' << gc[1] << ' ' << gc[3] << ' ' << gc[5] << "\t# discrete variables: binary, integer, nonlinear (b,c,o)\n";
        ostr << ' ' << jacCnt << ' ' << rowCols[0].size() << "\t# nonzeros in Jacobian, gradients\n";

        size_t maxLen[2] = { 0, 0 };
        for (int i = 0; i < 2 && _writeNames; i++) {
            for (string& n : names[i])
                maxLen[i] = max(maxLen[i], n.size());
        }
        ostr << ' ' << maxLen[1] << ' ' << maxLen[0] << "\t# max name lengths: constraints, variables\n";
        ostr << " 0 0 0 0 0\t# common exprs: b,c,o,c1,o1\n";

        // non-linear parts
        for (unsigned long r = 0; r < rows.size(); r++) {
            ostr << 'C' << r << '\n';
            writeTerms(ostr, nm->row(rows[r]), 0);
        }

        if (hasObj) {
            ostr << "O0 " << (mode[objIdx] == '+' ? 1 : 0) << '\n';
            writeTerms(ostr, nm->row(objIdx), nm->row(objIdx).constant);
        }

        // right hand sides
        if (!rows.empty())
            ostr << "r\n";
        for (unsigned long r : rows) {
            realType c = nm->row(r).constant;
            ostr << (mode[r] == 'L' ? 1 : (mode[r] == 'G' ? 2 : 4)) << ' ' << numStr(c == 0 ? 0 : -c) << '\n';
        }

        // bounds
        ostr << "b\n";
        for (Col& c : cols) {
            if (c.var->usedByCon() != 1) {
                // otherwise unused variable: fix it to the same value as with the pseudo constraint in the MPS format
                LinearModel::Coefficient fv(c.var);
                ostr << "4 " << numStr(fv.iCoeff ? (realType)fv.iCoeff : fv.rCoeff) << '\n';
            }
            else {
                CmplVal& lb = c.var->lowBound();
                CmplVal& ub = c.var->uppBound();
                bool hl = (lb && lb.t != TP_INFINITE);
                bool hu = (ub && ub.t != TP_INFINITE);
                string l = (hl ? numStr(lb.numAsReal()) : "");
                string u = (hu ? numStr(ub.numAsReal()) : "");

                if (hl && hu && l == u)
                    ostr << "4 " << l << '\n';
                else if (hl && hu)
                    ostr << "0 " << l << ' ' << u << '\n';
                else if (hu)
                    ostr << "1 " << u << '\n';
                else if (hl)
                    ostr << "2 " << l << '\n';
                else
                    ostr << "3\n";
            }
        }

        // linear parts
        if (!rows.empty()) {
            ostr << 'k' << cols.size() - 1 << '\n';
            unsigned long sum = 0;
            for (unsigned long i = 0; i + 1 < cols.size(); i++) {
                sum += cols[i].jacCnt;
                ostr << sum << '\n';
            }
        }

        for (unsigned long r = 1; r <= rows.size() + 1; r++) {
            // objective last
            map<unsigned long, realType>& rc = rowCols[r <= rows.size() ? r : 0];
            if (rc.empty())
                continue;

            map<unsigned long, realType> byNo;
            for (auto& c : rc)
                byNo[_colNo[c.first]] = c.second;

            if (r <= rows.size())
                ostr << 'J' << r - 1 << ' ' << byNo.size() << '\n';
            else
                ostr << "G0 " << byNo.size() << '\n';

            for (auto& c : byNo)
                ostr << c.first << ' ' << numStr(c.second) << '\n';
        }
    }

    /**
     * write non-linear part of a row
     * @param ostr          output to this stream
     * @param row           row to write
     * @param constant      constant term to add
     */
    void OutModelNl::writeTerms(ostream& ostr, const NLModel::Row& row, realType constant)
    {
        unsigned long cnt = row.terms.size() + (constant != 0 ? 1 : 0);
        if (!cnt) {
            writeNum(ostr, 0);
            return;
        }

        writeSum(ostr, cnt);
        for (const NLModel::Term& t : row.terms) {
            if (t.factor == -1) {
                writeOp(ostr, NL_OP_NEG);
            }
            else if (t.factor != 1) {
                writeOp(ostr, NL_OP_MULT);
                writeNum(ostr, t.factor);
            }
            writeExpr(ostr, t.expr);
        }

        if (constant != 0)
            writeNum(ostr, constant);
    }

    /**
     * write expression
     * @param ostr          output to this stream
     * @param v             formula, optimization variable or number
     */
    void OutModelNl::writeExpr(ostream& ostr, const CmplVal& v)
    {
        if (v.t == TP_FORMULA)
            writeExpr(ostr, v.valFormula());
        else if (v.t == TP_OPT_VAR)
            ostr << 'v' << _colNo[v.optVar()->id() - 1] << '\n';
        else
            writeNum(ostr, v.numAsReal());
    }

    /**
     * write expression
     * @param ostr          output to this stream
     * @param f             formula
     */
    void OutModelNl::writeExpr(ostream& ostr, const ValFormula *f)
    {
        const ValFormulaNonLinear *nl = dynamic_cast<const ValFormulaNonLinear *>(f);
        const ValFormulaVarProd *vp = dynamic_cast<const ValFormulaVarProd *>(f);

        if (nl) {
            writeNonLinear(ostr, nl);
        }
        else if (vp) {
            // part 0 is the numeric factor, all others are the variables
            ValFormula *vf = const_cast<ValFormula *>(f);
            unsigned pc = vf->partCount();
            realType fact = vf->getPart(0)->numAsReal(1);

            if (fact != 1) {
                writeOp(ostr, NL_OP_MULT);
                writeNum(ostr, fact);
            }
            for (unsigned i = 1; i < pc; i++) {
                if (i + 1 < pc)
                    writeOp(ostr, NL_OP_MULT);
                writeExpr(ostr, *(vf->getPart(i)));
            }
        }
        else {
            // linear combination or single variable with factor
            NLModel::Row row;
            if (!f->splitNL(row, 1))
                throw FunctionException("logical or conditional expression is not supported within a nonlinear expression", f->syntaxElem());

            unsigned long cnt = row.lin.size() + row.terms.size() + (row.constant != 0 ? 1 : 0);
            if (!cnt) {
                writeNum(ostr, 0);
                return;
            }

            writeSum(ostr, cnt);
            for (auto& c : row.lin) {
                if (c.second != 1) {
                    writeOp(ostr, NL_OP_MULT);
                    writeNum(ostr, c.second);
                }
                ostr << 'v' << _colNo[c.first - 1] << '\n';
            }

            if (!row.terms.empty() || row.constant != 0) {
                for (const NLModel::Term& t : row.terms) {
                    if (t.factor != 1) {
                        writeOp(ostr, NL_OP_MULT);
                        writeNum(ostr, t.factor);
                    }
                    writeExpr(ostr, t.expr);
                }
                if (row.constant != 0)
                    writeNum(ostr, row.constant);
            }
        }
    }

    /**
     * write general non-linear expression
     * @param ostr          output to this stream
     * @param f             formula
     */
    void OutModelNl::writeNonLinear(ostream& ostr, const ValFormulaNonLinear *f)
    {
        const vector<CmplValAuto>& args = f->args();
        bool scip = (_formatFunctions == FormatFunctionsScip);
        int op = -1;

        switch (f->oper()) {
            case ValFormulaNonLinear::operAdd:
                writeSum(ostr, args.size());
                break;

            case ValFormulaNonLinear::operMul:
                for (unsigned i = 0; i < args.size(); i++) {
                    if (i + 1 < args.size())
                        writeOp(ostr, NL_OP_MULT);
                    writeExpr(ostr, args[i]);
                }
                return;

            case ValFormulaNonLinear::operNeg:      op = NL_OP_NEG;     break;
            case ValFormulaNonLinear::operDiv:      op = NL_OP_DIV;     break;
            case ValFormulaNonLinear::operPow:      op = NL_OP_POW;     break;
            case ValFormulaNonLinear::funcSqrt:     op = NL_OP_SQRT;    break;
            case ValFormulaNonLinear::funcExp:      op = NL_OP_EXP;     break;
            case ValFormulaNonLinear::funcLn:       op = NL_OP_LOG;     break;
            case ValFormulaNonLinear::funcLg:       op = NL_OP_LOG10;   break;
            case ValFormulaNonLinear::funcSin:      op = NL_OP_SIN;     break;
            case ValFormulaNonLinear::funcCos:      op = NL_OP_COS;     break;
            case ValFormulaNonLinear::funcAbs:      op = NL_OP_ABS;     break;

            case ValFormulaNonLinear::funcLd:
                // ld(x) = ln(x) / ln(2)
                writeOp(ostr, NL_OP_MULT);
                writeNum(ostr, 1 / ::log((realType)2));
                op = NL_OP_LOG;
                break;

            case ValFormulaNonLinear::funcTan:
                if (scip) {
                    // tan(x) = sin(x) / cos(x)
                    writeOp(ostr, NL_OP_DIV);
                    writeOp(ostr, NL_OP_SIN);
                    writeExpr(ostr, args[0]);
                    op = NL_OP_COS;
                }
                else {
                    op = NL_OP_TAN;
                }
                break;

            case ValFormulaNonLinear::funcSinh:
            case ValFormulaNonLinear::funcCosh:
                if (scip) {
                    // sinh(x) = 0.5 * exp(x) - 0.5 * exp(-x), cosh(x) = 0.5 * exp(x) + 0.5 * exp(-x)
                    writeOp(ostr, NL_OP_PLUS);
                    writeOp(ostr, NL_OP_MULT);
                    writeNum(ostr, 0.5);
                    writeOp(ostr, NL_OP_EXP);
                    writeExpr(ostr, args[0]);
                    writeOp(ostr, NL_OP_MULT);
                    writeNum(ostr, (f->oper() == ValFormulaNonLinear::funcSinh ? -0.5 : 0.5));
                    writeOp(ostr, NL_OP_EXP);
                    op = NL_OP_NEG;
                }
                else {
                    op = (f->oper() == ValFormulaNonLinear::funcSinh ? NL_OP_SINH : NL_OP_COSH);
                }
                break;

            case ValFormulaNonLinear::funcTanh:
                if (scip) {
                    // tanh(x) = 1 - 2 / (exp(2 * x) + 1)
                    writeOp(ostr, NL_OP_PLUS);
                    writeNum(ostr, 1);
                    writeOp(ostr, NL_OP_DIV);
                    writeNum(ostr, -2);
                    writeOp(ostr, NL_OP_PLUS);
                    writeNum(ostr, 1);
                    writeOp(ostr, NL_OP_EXP);
                    writeOp(ostr, NL_OP_MULT);
                    writeNum(ostr, 2);
                }
                else {
                    op = NL_OP_TANH;
                }
                break;

            case ValFormulaNonLinear::funcAsin:
            case ValFormulaNonLinear::funcAcos:
            case ValFormulaNonLinear::funcAtan:
                if (scip)
                    throw FunctionException(_ctrl->printBuffer("function %s with optimization variables is not supported by solver SCIP", ValFormulaNonLinear::operName(f->oper())), f->syntaxElem());

                op = (f->oper() == ValFormulaNonLinear::funcAsin ? NL_OP_ASIN : (f->oper() == ValFormulaNonLinear::funcAcos ? NL_OP_ACOS : NL_OP_ATAN));
                break;
        }

        if (op >= 0)
            writeOp(ostr, op);

        for (const CmplVal& a : args)
            writeExpr(ostr, a);
    }

    /**
     * write start of a sum
     * @param ostr          output to this stream
     * @param cnt           count of summands (summands must be written subsequently)
     */
    void OutModelNl::writeSum(ostream& ostr, unsigned long cnt)
    {
        if (cnt == 2) {
            writeOp(ostr, NL_OP_PLUS);
        }
        else if (cnt > 2) {
            writeOp(ostr, NL_OP_SUM);
            ostr << cnt << '\n';
        }
    }

    /**
     * get number as string, as short as possible but without loss of precision
     * @param n             number
     */
    string OutModelNl::numStr(realType n)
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
    const SyntaxElement *OutModelNl::syntaxElement(unsigned id)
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
