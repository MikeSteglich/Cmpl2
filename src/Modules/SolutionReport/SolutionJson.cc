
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

#include <cmath>

#include "SolutionJson.hh"
#include "../../Control/MainControl.hh"
#include "../../CommonData/JsonValue.hh"
#include "../../CommonData/Solution.hh"

namespace cmpl
{
    // defines the module "solutionReportJson" that is implemented in class "SolutionJson".
    MODULE_CLASS( solutionReportJson, SolutionJson )

    /**
     * initialize modul, to call immediately after the constructor.
     */
    void SolutionJson::init(MainControl *ctrl, MainData *data, const char *name)
    {
        SolutionReport::init(ctrl, data, name);
        _write = false;
        _digits = 0;
    }


    /*********** handling of command line options **********/

    #define OPTION_SOLJSON_FILE             100
    #define OPTION_SOLJSON_DIGITS           101

    /**
     * register command line options options for delivery to this module
     */
    void SolutionJson::regModOptions(vector<CmdLineOptList::RegOption> &modOptReg)
    {
        SolutionReport::regModOptions(modOptReg);

        REG_CMDL_OPTION( OPTION_SOLJSON_FILE, "solution", 0, 1, CMDL_OPTION_NEG_NO_ARG, true );
        REG_CMDL_OPTION( OPTION_SOLJSON_DIGITS, "solution-digits", 1, 1, CMDL_OPTION_NEG_NO_ARG, true );
    }

    /**
     * parse single option from command line options, this function is called for every delivered option
     */
    bool SolutionJson::parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt)
    {
        if (SolutionReport::parseOption(ref, prio, opt))
            return true;

        switch (ref) {
            case OPTION_SOLJSON_FILE:
                _write = !opt->neg();
                if (_write) {
                    _file.setFile(_data, IO_MODE_FILE, (opt->size() > 0 ? &((*opt)[0]) : NULL), IO_FILE_SOLUTION_SOLJSON, true);
                    if (opt->size() > 0)
                        _file.setLocSrc(opt->argPos(0));
                    else
                        _file.setLocSrc(opt->loc(true));
                }
                return true;

            case OPTION_SOLJSON_DIGITS:
                _digits = (opt->neg() ? 0 : opt->argAsInt(0, _ctrl));
                return true;
        }

        return false;
    }

    /**
     * writes usage info for the module to stream
     */
    void SolutionJson::usage(ostream& s)
    {
        SolutionReport::usage(s);

        s << "  -solution [<file>]            write the solution as CmplSolution file (JSON)" << endl;
        s << "  -solution-digits <n>          significant digits of the values in the CmplSolution file (default: exact values)" << endl;
    }


    /**
     * run module function
     */
    void SolutionJson::run()
    {
        _ctrl->errHandler().setExecStep("run");

        GET_DATA(Solution, sol);
        if (!sol || !_write)
            return;

        CmplOutput(cout, "Writing solution to CmplSolution file > " + _file.fileNameReplaced());
        try {
            writeDocument(sol, *_file.open());
            _file.close();
        }
        catch (FileException& e) {
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, _ctrl->printBuffer("%s: write solution to file '%s'", e.what(), e.filename().c_str()), _file.locSrc());
        }
        catch (exception& ex) {
            _ctrl->errHandler().error(ERROR_LVL_NORMAL, "write solution as CmplSolution file error", _file.locSrc(), &ex);
        }
    }


    /**
     * write the document. The first and the last line contain only a brace and all others start with a space or a
     * closing bracket after one, so that programs can find the document in the output on stdout.
     */
    void SolutionJson::writeDocument(Solution *sol, ostream& ostr)
    {
        auto q = [](const string& s) { return JsonValue::quote(s); };
        auto qn = [](const string& s) { return s.empty() ? string("null") : JsonValue::quote(s); };

        ostr << "{\n  \"format\": \"CmplSolution\",\n  \"formatVersion\": " << CMPL_JSON_FORMAT_VERSION;
        ostr << ",\n  \"cmplVersion\": " << q(CMPL_VERSION) << ",\n  \"cmplBuild\": " << q(MainControl::build());
        ostr << ",\n  \"model\": {\"name\": " << q(sol->problemName()) << ", \"type\": " << qn(sol->modelType())
             << ", \"variables\": " << to_string(sol->nrOfVariables()) << ", \"constraints\": " << to_string(sol->nrOfConstraints()) << "}";
        ostr << ",\n  \"objective\": {\"name\": " << q(sol->objName()) << ", \"sense\": " << q(sol->objSense()) << "}";
        ostr << ",\n  \"solver\": {\"name\": " << q(sol->solver()) << ", \"message\": " << q(sol->statusText()) << "}";
        ostr << ",\n  \"status\": " << q(sol->statusCode());
        ostr << ",\n  \"display\": {\"variables\": " << q(StringStore::lrTrim(displayText(true))) << ", \"constraints\": " << q(StringStore::lrTrim(displayText(false))) << "}";
        ostr << ",\n  \"solutions\": [";

        for (int i = 0; i < sol->nrOfSolutions(); i++) {
            SingleSolution *s = sol->solution(i);
            ostr << (i ? "," : "") << "\n    {\n      \"status\": " << q(Solution::statusCode(s->status(), true));
            ostr << ",\n      \"solverStatus\": " << q(s->status());
            ostr << ",\n      \"objectiveValue\": " << JsonValue::numText(s->value(), _digits);
            ostr << ",\n      \"variables\": [";
            writeElements(sol, i, true, ostr);
            ostr << "],\n      \"constraints\": [";
            writeElements(sol, i, false, ostr);
            ostr << "]\n    }";
        }

        ostr << (sol->nrOfSolutions() > 0 ? "\n  ]" : "]") << "\n}\n";
    }

    /**
     * write the variables or constraints of a solution
     */
    void SolutionJson::writeElements(Solution *sol, int nr, bool vars, ostream& ostr)
    {
        SingleSolution *s = sol->solution(nr);
        bool first = true;

        for (unsigned long i : displayed(sol, nr, vars)) {
            SolutionElement *e = (vars ? s->variable(i) : s->constraint(i));
            double activity = (vars && e->type() != "C" ? round(e->activity()) : e->activity());

            ostr << (first ? "\n" : ",\n") << "        {\"name\": " << JsonValue::quote(e->name())
                 << ", \"symbol\": " << e->symbolJson() << ", \"index\": " << e->indexJson()
                 << ", \"type\": \"" << e->type() << "\", \"activity\": " << JsonValue::numText(activity, _digits)
                 << ", \"lowerBound\": " << JsonValue::numText(e->lowerBound(), _digits)
                 << ", \"upperBound\": " << JsonValue::numText(e->upperBound(), _digits)
                 << ", \"marginal\": " << (sol->hasMarginal() ? JsonValue::numText(e->marginal(), _digits) : string("null")) << "}";
            first = false;
        }

        if (!first)
            ostr << "\n      ";
    }
}
