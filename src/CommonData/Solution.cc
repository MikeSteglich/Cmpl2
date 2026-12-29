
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


#include "Solution.hh"
#include "ValFormula.hh"
#include "XmlReader.hh"

#include "../Control/MainData.hh"
#include "OptModel.hh"
#include "../Control/MainControl.hh"

#include "../Modules/OutModel/OutModelExtData.hh"



using namespace std;


namespace cmpl
{



DATA_CLASS( Solution );



/**
 * constructor
 */
ModelElement::ModelElement() {
    _type="";
    _name="";
    _lowerBound=0;
    _upperBound=0;
}


/**
 * constructor
 */
SolutionElement::SolutionElement() {
    _activity=0;
    _marginal=0;
    _modElement=NULL;
}


/**
 * constructor
 */
SingleSolution::SingleSolution() {
    _status="";
    _value=0;
}

/**
 * @brief calculates the activity of a constraint including its quadratic terms
 * @param sol       pointer to the Solution object
 * @param lm        linear or quadratic model by rows
 * @param row       index of the row in the model
 * @param vals      activities of all variables by index in the model (only used for general nonlinear models)
 * @return          activity of the constraint
 */
double SingleSolution::calculateConActivity(Solution* sol, LinearModel *lm, unsigned long row, const vector<realType>& vals)  {

    double conAct=0;

    for (const LinearModel::Coefficient& c : lm->coeffs()[row])
        conAct += (c.iCoeff != 0 ? (double)c.iCoeff : c.rCoeff) * _variables[sol->varMpsIdxByIdx(c.idRC - 1)].activity();

    if (lm->quadratic()) {
        const list<QLinearModel::CoefficientVarProd> *prods = ((QLinearModel *)lm)->rowProds(row + 1);
        if (prods) {
            for (const QLinearModel::CoefficientVarProd& c : *prods)
                conAct += (c.iCoeff != 0 ? (double)c.iCoeff : c.rCoeff) * _variables[sol->varMpsIdxByIdx(c.idRC - 1)].activity()
                                                                        * _variables[sol->varMpsIdxByIdx(c.idC2 - 1)].activity();
        }
    }

    if (lm->nonLinear()) {
        for (const NLModel::Term& t : ((NLModel *)lm)->row(row).terms)
            conAct += t.factor * t.expr->evaluate(vals);
    }

    return conAct;
}


/**
 * @brief sets all constraints of the solution, activities which the solver has not delivered are calculated
 *        (all variables of the solution have to be set before)
 * @param om        pointer to OptModel object
 * @param sol       pointer to the Solution object
 * @param lm        linear or quadratic model by rows
 * @param conElems  constraints delivered by the solver, by index of the constraint
 */
void SingleSolution::completeConstraints(OptModel *om, Solution* sol, LinearModel *lm, map<unsigned long, SolutionElement>& conElems)  {

    unsigned long rowCnt = om->rows().size();
    const char *mode = lm->mode();
    unsigned long idx=0;

    // activities of the variables by index in the model, for evaluating nonlinear expressions
    vector<realType> vals;
    if (lm->nonLinear()) {
        vals.resize(om->cols().size(), 0);
        for (unsigned long i=0; i<vals.size(); i++) {
            OptVar *ov = dynamic_cast<OptVar *>(om->cols()[i]);
            if (ov && ov->usedByCon() == 1)
                vals[i] = _variables[sol->varMpsIdxByIdx(i)].activity();
        }
    }

    for (unsigned long i=0; i<rowCnt; i++, mode++) {
        if (*mode && i!=om->objIdx()) {
            auto it = conElems.find(idx);
            if (it != conElems.end()) {
                setConstraint(it->second);
            }
            else {
                SolutionElement solElem;
                solElem.setActivity(calculateConActivity(sol, lm, i, vals));
                solElem.setModelElement(sol->modelConstraint(idx));
                setConstraint(solElem);
            }
            idx++;
        }
    }

    // pseudo constraints for otherwise unused variables, they are not part of the model
    for (; idx<sol->nrOfConstraints(); idx++) {
        auto it = conElems.find(idx);
        if (it != conElems.end()) {
            setConstraint(it->second);
        }
        else {
            // the variable is fixed to the right hand side
            SolutionElement solElem;
            solElem.setModelElement(sol->modelConstraint(idx));
            solElem.setActivity(solElem.lowerBound());
            setConstraint(solElem);
        }
    }
}


/**
 * @brief Returns for all constraints whether they have quadratic terms
 *        (Cplex and Gurobi don't write such constraints together with the linear ones)
 * @param om        pointer to OptModel object
 * @param lm        linear or quadratic model by rows
 * @return          vector by index of the constraint
 */
vector<bool> Solution::quadraticConstraints(OptModel *om, LinearModel *lm)  {

    vector<bool> ret(_nrOfConstraints, false);

    if (lm->quadratic()) {
        unsigned long rowCnt = om->rows().size();
        const char *mode = lm->mode();
        unsigned long idx=0;

        for (unsigned long i=0; i<rowCnt; i++, mode++) {
            if (*mode && i!=om->objIdx()) {
                ret[idx] = (((QLinearModel *)lm)->rowProds(i + 1) != NULL);
                idx++;
            }
        }
    }

    return ret;
}


/**
 * @brief Returns the bounds of a variable
 * @param ov            Pointer to OptVar object
 * @param lowerBound    lowerBound var
 * @param upperBound    upperBound
 */
void Solution::getVarBounds(OptVar *ov,double &lowerBound, double &upperBound ) {

    CmplVal& lb = ov->lowBound();
    CmplVal& ub = ov->uppBound();

    double inf = std::numeric_limits<double>::infinity();

    double lBound;
    double uBound;
    double diff;

    if (ov->lowBound().t == TP_REAL )
        lBound = ov->lowBound().v.r;
    else
        lBound = ov->lowBound().v.i;

    if (ov->uppBound().t == TP_REAL )
        uBound = ov->uppBound().v.r;
    else
        uBound = ov->uppBound().v.i;

    if (lb || ub) {
        if (lb)
            lowerBound=lBound;
        else
            lowerBound=-inf;

        if (ub)
            upperBound=uBound;
        else
            upperBound=inf;
    }
    else {
        lowerBound=-inf;
        upperBound=inf;
    }
}

/**
 * @brief prepares the Solution data objects
 * @param probName      name of the problem
 * @param solver        name of the solver
 * @param intRelaxation true if integers should be relaxed
 * @param md            pointer to main data object
 * @param mb            pointer to ModulBase object
 */
void Solution::prepareSolutionData(string probName, string solver,  bool intRelaxation, int addConForUnusedVar, MainData *md, ModuleBase *mb) {

#define GET_DATA_2(n,d)		n *d = (n *)(md->data(string(#n)))
    GET_DATA_2( OptModel , om);

    _probName=probName;
    _om = om;
    _solver=solver;
    _hasMarginal=true;
    _addConForUnusedVar=addConForUnusedVar;

    bool integerRelaxation = intRelaxation;

    unsigned long colCnt = om->cols().size();
    unsigned long rowCnt = om->rows().size();
    LinearModel *lm = (om->nonLinear() ? (LinearModel *)om->getNLModel() : om->getColModel());
    const char *mode;

    unsigned long conIdx=0;
    bool hasObj=false;

    StringStore *sstore = mb->modp()->data()->globStrings();
    string *colNames = om->colNames(sstore, 0, '_', 100);
    string *rowNames = om->rowNames(sstore, 0, '_', 100);

    mode = lm->mode();

    const LinearModel::Coefficient *rhs;
    rhs = lm->rhs();


    //_nrOfVariables=colCnt;
    _nrOfVariables=0;
    _nrOfIntegerVariables=0;

    mode = lm->mode();

    double inf = std::numeric_limits<double>::infinity();

    _objName=om->objName();
    _objSense=om->objSense();

    bool hasAddConUV = false;
    const char addConUVMode = 'E';
    const string addConUVName = "__acuv";

    for (unsigned long i = 0; i < rowCnt; i++, mode++, rhs++) {
        char m = *mode;
        if (m) {
            if (i != om->objIdx()) {
                ModelElement modElem;

                double bound;
                if (rhs->iCoeff!=0 || rhs->rCoeff == 0)  {

                    bound = double(rhs->iCoeff);

                } else {
                    bound = rhs->rCoeff;

                }

                if (m == 'E') {
                    modElem.setLowerBound(bound);
                    modElem.setUpperBound(bound);
                } else if (m == 'G') {
                    modElem.setLowerBound(bound);
                    modElem.setUpperBound(inf);
                } else if (m == 'L') {
                    modElem.setLowerBound(-inf);
                    modElem.setUpperBound(bound);
                } else  {
                    m='N';
                    modElem.setLowerBound(-inf);
                    modElem.setUpperBound(inf);
                }

                modElem.setName(rowNames[i]);

                string type;
                type.push_back(m);
                modElem.setType(type);

                _modConstraints.push_back(modElem);
                _rowNameMap[rowNames[i] ] = conIdx;
                _rowIdxMap[i]=conIdx;
                conIdx++;
            }
            else {
                _objRowPos=conIdx;
                hasObj=true;
            }
        }
    }

    if (_addConForUnusedVar) {
        for (unsigned long i = 0; i < colCnt; i++) {
            OptVar *ov = dynamic_cast<OptVar *>(om->cols()[i]);
            if (ov && ov->usedByCon() <= (_addConForUnusedVar == 2 ? 0 : -1)) {

                const LinearModel::Coefficient addConUVRhs(ov);

                ModelElement modElem;

                string rowName;
                rowName = "__acuv[" + to_string(i) + "]";
                modElem.setName(rowName);

                string type;
                type.push_back(addConUVMode);
                modElem.setType(type);

                double rhsVal;

                if (addConUVRhs.iCoeff != 0 || addConUVRhs.rCoeff == 0)
                    rhsVal = addConUVRhs.iCoeff;
                else
                    rhsVal = addConUVRhs.rCoeff;

                modElem.setLowerBound(rhsVal);
                modElem.setUpperBound(rhsVal);

                _modConstraints.push_back(modElem);

                hasAddConUV = true;
                _rowNameMap[ rowName ] = conIdx;

                conIdx++;
            }
        }
    }

    _nrOfConstraints=conIdx;
    if (!hasObj)
        _objRowPos=conIdx;

    bool hasInt = false;
    unsigned long mpsIdx=0;


    for (unsigned long i = 0; i < colCnt; i++) {
        OptVar *ov = dynamic_cast<OptVar *>(om->cols()[i]);
        if (ov) {

            if (ov->usedByCon() == 1) {
                _nrOfVariables++;
                if (ov->intVar() ) {
                    hasInt = true;
                    _hasMarginal=false;
                    _nrOfIntegerVariables++;
                }
                else {
                    ModelElement modElem;
                    modElem.setName(colNames[i]);
                    modElem.setType("C");

                    double lowerBound=0;
                    double upperBound=0;

                    getVarBounds(ov,lowerBound,upperBound);

                    modElem.setLowerBound( lowerBound);
                    modElem.setUpperBound( upperBound );

                    _colNameMap[colNames[i] ] = mpsIdx;
                    _colIdxMap[i]=mpsIdx;
                    //_colSolIdxMap[mpsIdx]=i;
                    mpsIdx++;
                    _modVariables.push_back(modElem);
                }
            }
            else if (hasAddConUV && ov->usedByCon() <= (_addConForUnusedVar == 2 ? 0 : -1))
            {
                // part of the instance for the solver, therefore it has to be counted as well
                _nrOfVariables++;

                ModelElement modElem;
                modElem.setName(colNames[i]);
                modElem.setType("C");

                double lowerBound=0;
                double upperBound=0;

                getVarBounds(ov,lowerBound,upperBound);

                modElem.setLowerBound( lowerBound);
                modElem.setUpperBound( upperBound );
                _colNameMap[colNames[i] ] = mpsIdx;
                _colIdxMap[i]=mpsIdx;
                //_colSolIdxMap[mpsIdx]=i;
                mpsIdx++;
                _modVariables.push_back(modElem);


            }
        }
    }

    if (hasInt) {

        //om->setIsInteger(true);

        for (unsigned long i = 0; i < colCnt; i++) {
            OptVar *ov = dynamic_cast<OptVar *>(om->cols()[i]);
            if (ov && ov->intVar()) {
                if (ov->usedByCon() == 1) {
                    ModelElement modElem;
                    modElem.setName(colNames[i]);

                    if (!integerRelaxation) {
                        if (ov->binVar())
                            modElem.setType("B");
                        else
                            modElem.setType("I");
                    } else {
                        modElem.setType("C");
                    }

                    double lowerBound=0;
                    double upperBound=0;

                    getVarBounds(ov,lowerBound,upperBound);

                    modElem.setLowerBound( lowerBound);
                    modElem.setUpperBound( upperBound );

                    _colNameMap[colNames[i] ] = mpsIdx;
                    _colIdxMap[i]=mpsIdx;
                    // _colSolIdxMap[mpsIdx]=i;
                    mpsIdx++;
                    _modVariables.push_back(modElem);
                }
            }
        }
    }
    if (integerRelaxation) {
        _hasMarginal=true;
        _nrOfIntegerVariables=0;
    }

    if ( om->modelProp().hasSos() )
        _hasMarginal=false;

}





/**
 * @brief fills the solution from a CmplSolutions document, e.g. of a cmpl server
 *        (written with all elements, see SolutionXml)
 * @param xml       content of the document
 */
void Solution::readFromXml(const string& xml)
{
    _om = NULL;
    _hasMarginal = true;
    _nrOfVariables = _nrOfIntegerVariables = _nrOfConstraints = _objRowPos = 0;
    _nrOfSolutions = 0;
    bool missingMarginal = false, foundMarginal = false;

    XmlReader r(xml);
    while (r.next()) {
        const string& tag = r.name();

        if (tag == "instanceName")
            _probName = r.text();
        else if (tag == "objectiveName")
            _objName = r.text();
        else if (tag == "objectiveSense")
            _objSense = r.text();
        else if (tag == "solverName")
            _solver = r.text();
        else if (tag == "solverMsg")
            _status = r.text();
        else if (tag == "nrOfVariables")
            _nrOfVariables = strtoul(r.text().c_str(), NULL, 10);
        else if (tag == "nrOfConstraints")
            _nrOfConstraints = strtoul(r.text().c_str(), NULL, 10);

        else if (tag == "solution") {
            SingleSolution s;
            s.setStatus(r.attr("status"));
            s.setValue(strtod(r.attr("value").c_str(), NULL));
            _solutions.push_back(s);
        }

        else if ((tag == "variable" || tag == "constraint") && !_solutions.empty()) {
            bool var = (tag == "variable");
            string marginal = r.attr("marginal");
            SolutionElement e;
            e.setActivity(strtod(r.attr("activity").c_str(), NULL));
            e.setMarginal(strtod(marginal.c_str(), NULL));
            // single elements can be without marginal
            if (marginal == "NaN")
                missingMarginal = true;
            else
                foundMarginal = true;

            if (var)
                _solutions.back().setVariable(e);
            else
                _solutions.back().setConstraint(e);

            // names, types and bounds are the same in all solutions
            if (_solutions.size() == 1) {
                ModelElement m;
                m.setName(r.attr("name"));
                m.setType(r.attr("type"));
                m.setLowerBound(strtod(r.attr("lowerBound").c_str(), NULL));
                m.setUpperBound(strtod(r.attr("upperBound").c_str(), NULL));
                (var ? _modVariables : _modConstraints).push_back(m);
                if (var && m.type() != "C")
                    _nrOfIntegerVariables++;
            }
        }
    }

    _hasMarginal = (foundMarginal || !missingMarginal);

    _nrOfSolutions = _solutions.size();
    for (SingleSolution& s : _solutions) {
        if (s.variables()->size() != _nrOfVariables || s.constraints()->size() != _nrOfConstraints
                || _modVariables.size() != _nrOfVariables || _modConstraints.size() != _nrOfConstraints)
            throw runtime_error("the solution is incomplete");

        for (unsigned long i = 0; i < _nrOfVariables; i++)
            s.variable(i)->setModelElement(&_modVariables[i]);
        for (unsigned long i = 0; i < _nrOfConstraints; i++)
            s.constraint(i)->setModelElement(&_modConstraints[i]);
    }
}


/**
 * delete all data
 */
void Solution::cleanUp()
{
    //TODO


}


/**
 * check if serialization to or from stream should be done for the data object
 * @param si		serialization info
 * @param data		main data object
 * @return			true if serialization should be done
 */
bool Solution::checkSerialize(MainData::SerializeInfo& si, const MainData *data)
{
    //TODO
    return false;
}


/**
 * write data object to output stream
 * @param si		serialization info
 * @param data		main data object
 */
void Solution::serializeTo(MainData::SerializeInfo& si, const MainData *data)
{
    //TODO
}


/**
 * fill data object from input stream
 * @param si		serialization info
 * @param data		main data object
 * @param pos		position of input string, returns iterated position
 * @param subCnt	count of sub data objects
 * @param lc		line count per element or 0 if elements are len coded
 * @param rline		remaining section start line
 */
void Solution::deserializeFrom(MainData::SerializeInfo& si, const MainData *data, int subCnt, int lc, string &rline)
{
    //TODO
}



}
