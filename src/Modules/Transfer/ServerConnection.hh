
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


#ifndef SERVERCONNECTION_HH
#define SERVERCONNECTION_HH

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../Control/TmpDir.hh"

using namespace std;


namespace cmpl
{
	/**
	 * <code>JsonValue</code> is a JSON value, as far as needed for the messages of the cmpl server
	 */
	class JsonValue
	{
	public:
		enum Type { null, boolean, number, text, array, object };

	private:
		Type _type;
		double _number;							///< value for number and boolean
		string _text;							///< value for text
		vector<JsonValue> _items;				///< values of array or object
		vector<string> _keys;					///< keys of object, in the order of _items

	public:
		JsonValue(): _type(null), _number(0)						{ }
		JsonValue(double n): _type(number), _number(n)				{ }
		JsonValue(const string& s): _type(text), _number(0), _text(s)	{ }
		JsonValue(const char *s): _type(text), _number(0), _text(s)	{ }
		JsonValue(Type t): _type(t), _number(0)						{ }

		Type type() const											{ return _type; }
		double num() const											{ return _number; }
		const string& str() const									{ return _text; }
		const vector<JsonValue>& items() const						{ return _items; }
		const vector<string>& keys() const							{ return _keys; }

		/**
		 * append a value to an array
		 */
		void add(const JsonValue& v)								{ _items.push_back(v); }

		/**
		 * append a value to an object
		 */
		void add(const string& key, const JsonValue& v)				{ _keys.push_back(key); _items.push_back(v); }

		/**
		 * get value of an object, null if there is no such key
		 */
		const JsonValue& operator[] (const char *key) const;

		/**
		 * write as JSON
		 * @param res		string to append to
		 */
		void write(string& res) const;

		/**
		 * parse a JSON document
		 * @param doc		document
		 * @return			value; throws runtime_error if the document is no JSON
		 */
		static JsonValue parse(const string& doc);

		/**
		 * test whether a string is valid UTF-8 and therefore written unchanged
		 */
		static bool isUtf8(const string& str);

	private:
		void parseValue(const string& doc, size_t& pos, int depth);
		static void writeString(string& res, const string& str);
		static string parseString(const string& doc, size_t& pos);
	};


	/**
	 * error of a request to the cmpl server
	 */
	class ServerException : public runtime_error
	{
	private:
		int _httpCode;							///< HTTP status code / 0: no answer from a server
		bool _retry;							///< it makes sense to repeat the request

	public:
		ServerException(const string& msg, int httpCode, bool retry): runtime_error(msg), _httpCode(httpCode), _retry(retry)	{ }

		int httpCode() const			{ return _httpCode; }
		bool retry() const				{ return _retry; }
	};


	/**
	 * <code>ServerConnection</code> sends requests to a cmpl server, see docs/api.md of the server for its interface.
	 * HTTP is done by the program curl, which is part of macOS, Windows and most Linux distributions. The API key is
	 * passed to curl through a pipe, it is never visible in a command line or stored in a temporary file.
	 *
	 * While such an object exists, the signals SIGINT, SIGTERM and SIGHUP (Ctrl-C under Windows) only set interrupted(),
	 * so that a problem on the server can be cancelled. The destructor then ends the process in the usual way.
	 */
	class ServerConnection
	{
	private:
		string _url;							///< url of the server without / at the end
		string _key;							///< API key / empty: none
		TmpDir _tmpDir;							///< private directory for requests and answers

	public:
		/**
		 * constructor
		 * @param url		url of the server without / at the end
		 * @param key		API key / empty: none
		 */
		ServerConnection(const string& url, const string& key);

		/**
		 * destructor
		 */
		~ServerConnection();

		/**
		 * get information about the server
		 */
		JsonValue info()											{ return request("/v1/info", NULL, 30, false); }

		/**
		 * send a request
		 * @param path		path of the request
		 * @param body		body for POST / NULL: GET
		 * @param maxTime	maximal time in seconds
		 * @param breakable	give up the request if a signal arrives
		 * @return			answer; throws ServerException if the request was rejected or not possible
		 */
		JsonValue request(const char *path, const JsonValue *body, int maxTime, bool breakable);

		/**
		 * user or operating system want to end the process
		 */
		static bool interrupted();

		/**
		 * wait, but not longer than until interrupted() is set
		 * @param ms		time in milliseconds
		 */
		static void wait(int ms);

	private:
		// not copyable because of the directory and the signal handlers
		ServerConnection(const ServerConnection&);
		ServerConnection& operator= (const ServerConnection&);

		/**
		 * run curl
		 * @param config	configuration for curl
		 * @param breakable	end curl if a signal arrives
		 * @return			exit code of curl / 127: curl not found
		 */
		static int runCurl(const string& config, bool breakable);
	};
}

#endif // SERVERCONNECTION_HH
