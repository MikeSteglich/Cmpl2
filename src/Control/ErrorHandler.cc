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


#include <cstring>
#include <sstream>

#include "ErrorHandler.hh"
#include "FileBase.hh"
#include "MainControl.hh"
#include "MainData.hh"
#include "../CommonData/JsonValue.hh"


namespace cmpl
{
	/* **************** initialization ************* */

	/**
	 * constructor
	 */
	ErrorHandler::ErrorHandler()
	{
		_errOut = NULL;
        _cmplMsgOut = _cmplMsgXmlOut = NULL;
        _cmplMsgWritten = false;

		_curModule = NULL;
		_execStep = NULL;

		_errorLevelName = new const char*[6] {
			"none",
			"warning",
			"error",
			"error",
			"error",
			"fatal error",
		};

	}

	/**
	 * destructor
	 */
	ErrorHandler::~ErrorHandler()
	{
        delete[] _errorLevelName;
	}

	/**
	 * initialize
	 * @param ctrl			main object
	 */
	void ErrorHandler::init(MainControl *ctrl)
	{
		_ctrl = ctrl;
		_ctrl->data()->resetErrors();
	}


    /* **************** error output ************* */

	/**
	 * output error message and possible original exception.
	 * @param level         one of ERROR_LVL_*
	 * @param cont			error entry continues the previous entry
	 * @param msg           error message
	 * @param loc           error location
	 * @param orgExc        original exception or NULL
	 * @param fatal         flag whether to throw FatalException / -1: according to level
	 */
	void ErrorHandler::error(int level, bool cont, const char *msg, const LocationInfo& loc, exception* orgExc, int fatal)
	{

        try {
            LockGlobalGuard lckE(true, LockGlobalGuard::errLock);

            if (!cont && level == ERROR_LVL_WARN && MAX_WARN_COUNT >= 0 && _ctrl->data()->warnCnt() > MAX_WARN_COUNT)
                return;

            _ctrl->data()->addError(level, cont, msg, orgExc, _curModule, _execStep, loc);

            if (_errOut || (!_errOut && !_cmplMsgOut && !_cmplMsgXmlOut) || ((_errOut || _cmplMsgOut || _cmplMsgXmlOut) && ERROR_LVL_FATAL)) {
                LockGlobalGuard lckO(true, LockGlobalGuard::coutLock);
                ostream *oOut = openOutput();
    
                if (!cont) {
                    *oOut << _errorLevelName[level] << " (module " << _curModule;
                    if (_execStep)
                        *oOut << ": " << _execStep;
                    *oOut << "): ";
                }
                else {
                    *oOut << "                ";
                }

                *oOut << msg;
                if (orgExc)
                    *oOut << ": " << orgExc->what();

                *oOut << "; at " << loc << endl;

                if (!cont) {
                    if (level == ERROR_LVL_WARN) {
                        if (MAX_WARN_COUNT >= 0 && _ctrl->data()->warnCnt() > MAX_WARN_COUNT) {
                            *oOut << "to much warnings, suppress further warnings" << endl;
                        }
                    }
                    else {
                        if (MAX_ERROR_COUNT >= 0 && _ctrl->data()->errorCnt() > MAX_ERROR_COUNT) {
                            *oOut << "to much errors, giving up" << endl;

                            if (level < ERROR_LVL_CANCEL)
                                level = ERROR_LVL_CANCEL;

                            if (_ctrl->data()->errorLevelMax() < ERROR_LVL_CANCEL)
                                _ctrl->data()->setErrorLevelMax(ERROR_LVL_CANCEL);
                        }
                    }
                }

                closeOutput();
            }
        }
        catch (exception& e) {
            LockGlobalGuard lckO(true, LockGlobalGuard::coutLock);
            cerr << "Fatal cmpl error: Exception in error handling: " << e.what() << endl;
            level = ERROR_LVL_FATAL;
        }

        if (fatal > 0 || (fatal < 0 && level == ERROR_LVL_FATAL))
            throw FatalException(100, _curModule, _execStep, (orgExc ? orgExc->what() : NULL));

        if (level >= ERROR_LVL_CANCEL)
            throw ModuleException();
	}


    /**
     * get whether a message has already been reported, e.g. by the precompiler here and again by a cmpl server
     * @param text          message with location in the form "<message>; at <location>"
     */
    bool ErrorHandler::isReported(const string& text)
    {
        if (_ctrl->data()->errorList()) {
            for (const MainData::ErrorEntry& e : *_ctrl->data()->errorList()) {
                ostringstream s;
                s << e.msg;
                if (e.exc)
                    s << ": " << e.exc;
                s << "; at " << *e.loc;
                if (s.str() == text)
                    return true;
            }
        }
        return false;
    }

    /**
     * insert a message of a cmpl server. It is only written to an error file, because the output of the server
     * already contains it.
     * @param msg           message as part of the CmplMessages document
     */
    void ErrorHandler::serverMessage(const JsonValue& msg)
    {
        const string& type = msg["type"].str();
        int level = (type == "warning" ? ERROR_LVL_WARN : type == "fatal" ? ERROR_LVL_FATAL : ERROR_LVL_NORMAL);

        addServerMessage(level, false, msg["module"].str(), msg);
        for (const JsonValue& m : msg["related"].items())
            addServerMessage(level, true, "", m);
    }

    /**
     * insert a message or a further location of a message of a cmpl server
     */
    void ErrorHandler::addServerMessage(int level, bool cont, const string& module, const JsonValue& msg)
    {
        const string& text = msg["text"].str();
        const string& loc = msg["locationText"].str();
        string locJson = "\"location\": ";
        msg["location"].write(locJson);
        if (!msg["calledFrom"].isNull()) {
            locJson += ", \"calledFrom\": ";
            msg["calledFrom"].write(locJson);
        }

        StringStore *ss = _ctrl->data()->globStrings();
        LocationInfo li(PositionInfo(POSITION_TYPE_DESCR, ss->store(loc)));
        _ctrl->data()->addError(level, cont, text.c_str(), NULL, ss->store(module), "", li, locJson.c_str());

        if (_errOut && _errOut->mode() == IO_MODE_FILE) {
            ostream *oOut = openOutput();
            if (cont)
                *oOut << "                ";
            else
                *oOut << _errorLevelName[level] << " (module " << module << "): ";
            *oOut << text << "; at " << loc << endl;
            closeOutput();
        }
    }


    /**
     * get place in a file as JSON
     * @param line          line / 0: not known; column in the same way
     */
    static string placeJson(const string& file, unsigned line, unsigned col, unsigned endLine, unsigned endCol)
    {
        auto num = [](unsigned n) { return n ? to_string(n) : string("null"); };
        return "{\"file\": " + JsonValue::quote(file) + ", \"line\": " + num(line) + ", \"column\": " + num(col)
                + ", \"endLine\": " + num(endLine) + ", \"endColumn\": " + num(endCol) + "}";
    }

    /**
     * get location and calledFrom of a message as JSON text
     */
    static string locationJson(const MainData::ErrorEntry& e)
    {
        if (e.locJson)
            return e.locJson;

        vector<string> places;

        // errors within a data file: this place is only part of the message, the location is that of the header line in the model
        string msg = e.msg;
        size_t p = msg.rfind(", in '"), q = msg.rfind("' line ");
        if (p != string::npos && q != string::npos && p + 6 <= q && msg.size() > q + 7 && msg.find_first_not_of("0123456789", q + 7) == string::npos) {
            unsigned line = strtoul(msg.c_str() + q + 7, NULL, 10);
            places.push_back(placeJson(msg.substr(p + 6, q - p - 6), line, 0, line, 0));
        }

        for (const LocationInfo *loc = e.loc; loc; loc = loc->inLoc()) {
            while (loc->fixLoc())
                loc = loc->fixLoc();

            // no place within a file, e.g. command line
            const PositionInfo& b = loc->begin();
            if (!b.hasLine() || b.isString())
                continue;

            PositionInfo l = loc->end() - 1;
            if (!l.hasLine() || strcmp(l.name(), b.name()) != 0)
                l = b;
            places.push_back(placeJson(b.name(), b.line(), b.col(), l.line(), l.col()));
        }

        string res = "\"location\": " + (places.empty() ? string("null") : places[0]);
        for (size_t i = 1; i < places.size(); i++)
            res += (i == 1 ? ", \"calledFrom\": [" : ", ") + places[i];
        return res + (places.size() > 1 ? "]" : "");
    }

    /**
     * write error messages to cmplMsg file
     * @param fatal         after a fatal error: only as JSON, the former XML format has never been written then
     */
    void ErrorHandler::writeCmplMsg(bool fatal, const string& failure)
    {
        // not a second time, if the error comes after the messages have been written
        if (_cmplMsgWritten)
            return;
        _cmplMsgWritten = true;

        for (int xml = 0; xml < (fatal ? 1 : 2); xml++) {
            FileOutput *out = (xml ? _cmplMsgXmlOut : _cmplMsgOut);
            if (!out)
                continue;

            try {
                _ctrl->CmplOutput(cout, (xml ? "Writing CmplMessages to XML file > " : "Writing CmplMessages to file > ") + out->fileNameReplaced());
                if (xml)
                    writeCmplMsgXml(*out->open());
                else
                    writeCmplMsgJson(*out->open(), failure);
                out->close();
            }
            catch (exception& e) {
                cerr << "Fatal cmpl error: Exception in error handling: " << e.what() << endl;
            }
        }
    }

    /**
     * write error messages as JSON. The first and the last line contain only a brace, as in the CmplSolution document
     */
    void ErrorHandler::writeCmplMsgJson(ostream& ostr, const string& failure)
    {
        MainData *data = _ctrl->data();
        bool onlyFailure = (!failure.empty() && data->errorCnt() == 0);
        ostr << "{\n  \"format\": \"CmplMessages\",\n  \"formatVersion\": " << CMPL_JSON_FORMAT_VERSION
             << ",\n  \"cmplVersion\": " << JsonValue::quote(CMPL_VERSION) << ",\n  \"cmplBuild\": " << JsonValue::quote(MainControl::build())
             << ",\n  \"model\": " << JsonValue::quote(string(data->cmplFileBase()) + ".cmpl")
             << ",\n  \"status\": \"" << (data->errorCnt() > 0 || onlyFailure ? "error" : data->warnCnt() > 0 ? "warning" : "ok") << "\""
             << ",\n  \"messages\": [";

        bool first = true, related = false;
        if (data->errorList()) {
            for (const MainData::ErrorEntry& e : *data->errorList()) {
                string text = string(e.msg) + (e.exc ? string(": ") + e.exc : string());
                ostringstream loc;
                loc << *e.loc;
                string place = "\"text\": " + JsonValue::quote(text) + ", " + locationJson(e) + ", \"locationText\": " + JsonValue::quote(loc.str());

                if (e.cont && !first) {
                    // further location of the previous message
                    ostr << (related ? ",\n" : ",\n     \"related\": [\n") << "       {" << place << "}";
                    related = true;
                    continue;
                }
                if (!first)
                    ostr << (related ? "]}," : "},");
                ostr << "\n    {\"type\": \"" << (e.lvl == ERROR_LVL_WARN ? "warning" : e.lvl == ERROR_LVL_FATAL ? "fatal" : "error")
                     << "\", \"module\": " << JsonValue::quote(e.module) << ",\n     " << place;
                first = related = false;
            }
        }
        if (onlyFailure) {
            if (!first)
                ostr << (related ? "]}," : "},");
            ostr << "\n    {\"type\": \"fatal\", \"module\": " << JsonValue::quote(_curModule ? _curModule : "")
                 << ",\n     \"text\": " << JsonValue::quote(failure) << ", \"location\": null, \"locationText\": \"\"";
            first = related = false;
        }
        ostr << (first ? "]" : related ? "]}\n  ]" : "}\n  ]") << "\n}\n";
    }

    /**
     * write error messages in the former XML format
     */
    void ErrorHandler::writeCmplMsgXml(ostream& ostr)
    {
        ostr << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" << endl;
        ostr << "<CmplMessages version=\"1.2\">" << endl;

        ostr << "\t<general>"<< endl;

        ostr << "\t\t<instanceName>" << _ctrl->modp()->data()->cmplFileBase()  << ".cmpl</instanceName>" << endl;

        if (_ctrl->data()->errorCnt() > 0) {
            ostr <<"\t\t<generalStatus>error</generalStatus>"<< endl;
            ostr << "\t\t<message>cmpl finished with errors</message>" << endl;
        }
        else if (_ctrl->data()->warnCnt() > 0){
            ostr << "\t\t<generalStatus>warning</generalStatus>" << endl;
            ostr << "\t\t<message>cmpl finished with warnings</message>" << endl;
        }
        else {
            ostr << "\t\t<generalStatus>normal</generalStatus>" << endl;
            ostr << "\t\t<message>cmpl finished normal</message>" << endl;
        }

        ostr << "\t\t<cmplVersion>" << CMPL_VERSION << "</cmplVersion>" << endl;
        ostr << "\t</general>" << endl;

        if ( (_ctrl->data()->errorCnt() + _ctrl->data()->warnCnt())  > 0)
        {

            ostr << "\t<messages numberOfMessages=\""<< (_ctrl->data()->errorCnt() + _ctrl->data()->warnCnt()) << "\">" << endl;


            for (MainData::ErrorEntry e: *_ctrl->data()->errorList())
            {
                ostr << "\t\t<message";

                ostr << " type =\"" << _errorLevelName[e.lvl] <<"\"";

                ostr << " module =\"";
                if (!e.cont)
                    ostr << e.module <<"\"";
                else
                    ostr << "\"";

                ostringstream locStr;
                locStr << *e.loc;
                string loc = locStr.str();
                ostr << " location=\"" << StringStore::encodeXml(loc) << "\"";

                string msgString = e.msg;
                msgString = StringStore::encodeXml(msgString);

                ostr << " description=\"" << msgString << "\"";

                ostr << "/>" << endl;
            }

            ostr << "\t</messages>" << endl;
        }

        ostr << "</CmplMessages>" << endl;
    }


    /* **************** internal functions ************* */

	/**
	 * opens the output for an error
	 * @return      stream for writing
	 */
    ostream* ErrorHandler::openOutput()
	{
		try {
			if (_errOut)
                return _errOut->open(ios_base::app);
		}
		catch (FileException& e) {
			cerr << e.what() << ": error output file '" << e.filename() << "': using stderr instead";
		}
		catch (exception& e) {
			cerr << "error: open error output file: " << e.what() << ": using stderr instead";
		}

		return &cerr;
	}

	/**
	 * close the output for an error
	 */
	void ErrorHandler::closeOutput()
	{
		if (_errOut)
			_errOut->close();
		else
			cerr.flush();
	}

	/**
	 * sets the current module and exec step
	 * @param curModule         name of current executed module / NULL: don't set module
	 * @param execStep          current step of execution within the module
	 * @param except            throw exception, if any error at least of this error level occured up to here
	 */
	void ErrorHandler::setCurModule(const char *curModule, const char *execStep, int except)
	{
		if (_ctrl->data()->errorLevelMax() >= except)
			throw ModuleException();

		if (curModule)
			_curModule = curModule;

		_execStep = execStep;
	}


	/* **************** FatalException ************* */

	/**
	 * constructor
	 * @param exitCode          exit Code
	 * @param curModule         name of current executed module
	 * @param execStep          current step of execution within the module
	 * @param orgExc            what() from original exception
	 */
	FatalException::FatalException(int exitCode, const char *curModule, const char *execStep, const char *orgExc)
	{
		_exitCode = exitCode;
		_curModule = curModule;
		_execStep = execStep;

		if (orgExc && *orgExc) {
			string s1("cmpl fatal exception: ");
			_what = s1 + orgExc;
		}
		else {
			_what = "cmpl fatal exception";
		}
	}
}

