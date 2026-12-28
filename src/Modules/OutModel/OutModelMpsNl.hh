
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


#ifndef OUTMODELMPSNL_HH
#define OUTMODELMPSNL_HH

#include <string>
#include <iostream>

#include "../../Control/ModuleBase.hh"
#include "../../CommonData/OptModel.hh"
#include "../../CommonData/ValFormula.hh"
#include "../../CommonData/SyntaxElements.hh"


using namespace std;


namespace cmpl
{
    /**
     * <code>OutModelMpsNl</code> is used to write a general non-linear model to a file in the free MPS format
     * with the sections NLOBJ and NLCONS for non-linear expressions, as it can be read by Gurobi since version 14.
     */
    class OutModelMpsNl : public ModuleBase
    {
    private:
        /**
         * exception for expression which is not supported
         */
        class ExpressionException : public runtime_error
        {
        public:
            unsigned syntaxElem;                ///< syntax element id

            /**
             * constructor
             */
            ExpressionException(string msg, unsigned se): runtime_error(msg), syntaxElem(se)      { }
        };

        /**
         * expression tree as it is written to the file
         */
        struct Node
        {
            string oper;                        ///< name of the operation, CONSTANT or VARIABLE
            string data;                        ///< number or name of variable / -1: node is an operation
            vector<Node> args;                  ///< arguments of an operation

            /**
             * constructor for constant or variable
             */
            Node(string op, string d): oper(op), data(d)                { }

            /**
             * constructor for operation
             */
            Node(string op, vector<Node> a): oper(op), data("-1"), args(a)     { }
        };

        /**
         * non-linear constraint
         */
        struct NLCon
        {
            string name;                        ///< name of the constraint
            char mode;                          ///< L, G or E
            realType rhs;                       ///< right hand side
            Node expr;                          ///< left hand side

            /**
             * constructor
             */
            NLCon(string n, char m, realType r, Node e): name(n), mode(m), rhs(r), expr(e)      { }
        };

        /**
         * additional variable, needed for functions which are not supported within expressions
         */
        struct AuxVar
        {
            string name;                        ///< name of the variable
            bool bounded;                       ///< variable has bounds
            realType lb;                        ///< lower bound (if bounded)
            realType ub;                        ///< upper bound (if bounded)
        };

    private:
        FileOutput *_mpsFile;                   ///< write model to this file / NULL: no output
        bool _exportOnly;                       ///< file is written as export (not for a solver)

        string _objName;                        ///< name of the objective to use
        bool _integerRelaxation;                ///< use integer variables as continuous variables
        int _addConForUnusedVar;                ///< fix otherwise unused variable: 0: no / 1: yes if unused because of deletion of a constraint / 2: yes for all)

        SyntaxElement *_syntaxStructure;                        ///< root element of syntax structure of cmpl input
        map<unsigned, const SyntaxElement *> *_syntaxElems;     ///< syntax elements by id, only filled for error output

        string *_colNames;                      ///< names of the variables by identy number - 1
        vector<AuxVar> _auxVars;                ///< additional variables
        vector<NLCon> _nlCons;                  ///< non-linear constraints
        vector<pair<string, string> > _absCons; ///< constraints of the form: first variable is the absolute value of the second one


    public:
        /**
         * destructor
         */
        ~OutModelMpsNl();


        /************** overwritten methods of <code>ModuleBase</code> **********/

    public:
        /**
         * initialize modul, to call immediately after the constructor.
         * @param ctrl			main object
         * @param data			data object
         * @param name			module name (or alias)
         */
        void init(MainControl *ctrl, MainData *data, const char *name) override;

        /**
         * run module function
         */
        void run() override;

    protected:
        /**
         * register command line options options for delivery to this module
         * @param modOptReg		vector to register in
         */
        void regModOptions(vector<CmdLineOptList::RegOption> &modOptReg) override;

        /**
         * parse single option from command line options, this function is called for every delivered option
         * @param ref			reference number of option registration, should be used for discriminate the options
         * @param prio			priority value of option
         * @param opt			option
         * @return				true if option is used by the module
         */
        bool parseOption(int ref, int prio, CmdLineOptList::SingleOption *opt) override;

        /**
         * writes usage info for the module to stream
         * @param s				stream to write to
         */
        void usage(ostream& s) override;


        /************** module functionality **********/

    private:
        /**
         * write generated model to file
         * @param om			generated model
         */
        void writeModel(OptModel *om);

        /**
         * write generated model to stream
         * @param om			generated model
         * @param ostr			output to this stream
         */
        void writeModel(OptModel *om, ostream& ostr);

        /**
         * write bounds of a variable
         * @param ostr          output to this stream
         * @param name          name of the variable
         * @param lb            lower bound / NULL: none
         * @param ub            upper bound / NULL: none
         */
        void writeBounds(ostream& ostr, const string& name, const realType *lb, const realType *ub);

        /**
         * write expression tree
         * @param ostr          output to this stream
         * @param n             root node
         */
        void writeTree(ostream& ostr, const Node& n);

        /**
         * write node of an expression tree and all nodes below
         * @param ostr          output to this stream
         * @param n             node
         * @param parent        number of the parent node / -1: root
         * @param cnt           count of nodes already written
         */
        void writeNode(ostream& ostr, const Node& n, long parent, long& cnt);

        /**
         * get expression for a row
         * @param row           row
         * @param lin           include linear part
         * @param constant      include constant term
         */
        Node rowExpr(const NLModel::Row& row, bool lin, bool constant);

        /**
         * get expression
         * @param v             formula, optimization variable or number
         */
        Node expr(const CmplVal& v);

        /**
         * get expression
         * @param f             formula
         */
        Node expr(const ValFormula *f);

        /**
         * get expression for general non-linear formula
         * @param f             formula
         */
        Node exprNonLinear(const ValFormulaNonLinear *f);

        /**
         * add a variable
         * @param bounded       variable has bounds
         * @param lb            lower bound
         * @param ub            upper bound
         * @return              variable as expression
         */
        Node addAuxVar(bool bounded, realType lb = 0, realType ub = 0);

        /**
         * add the constraint that two expressions are equal
         */
        void addAuxCon(const Node& e1, const Node& e2);

        /**
         * get expressions for number, variable, product with a factor, sum
         */
        static Node num(realType n)                         { return Node("CONSTANT", numStr(n)); }
        static Node var(const string& name)                 { return Node("VARIABLE", name); }
        static Node product(realType f, const Node& e)      { return (f == 1 ? e : Node("MULTIPLY", { num(f), e })); }
        static Node sum(const vector<Node>& a)              { return (a.empty() ? num(0) : (a.size() == 1 ? a[0] : Node("PLUS", a))); }

        /**
         * get number as string, as short as possible but without loss of precision
         * @param n             number
         */
        static string numStr(realType n);

        /**
         * get the syntax element for a given id
         * @param id            id of syntax element
         * @return              syntax element
         */
        const SyntaxElement *syntaxElement(unsigned id);
    };
}

#endif // OUTMODELMPSNL_HH
