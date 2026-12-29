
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


#ifndef JSONVALUE_HH
#define JSONVALUE_HH

#include <string>
#include <vector>

namespace cmpl
{
	/**
	 * <code>JsonValue</code> is a JSON value: requests and results of the cmpl server, solutions and messages.
	 * It depends on nothing else, because the library XlsData uses it too.
	 */
	class JsonValue
	{
	public:
		enum Type { null, boolean, number, text, array, object };

	private:
		Type _type;
		double _number;							///< value for number and boolean
		std::string _text;							///< value for text
		std::vector<JsonValue> _items;				///< values of array or object
		std::vector<std::string> _keys;					///< keys of object, in the order of _items

	public:
		JsonValue(): _type(null), _number(0)						{ }
		JsonValue(double n): _type(number), _number(n)				{ }
		JsonValue(const std::string& s): _type(text), _number(0), _text(s)	{ }
		JsonValue(const char *s): _type(text), _number(0), _text(s)	{ }
		JsonValue(Type t): _type(t), _number(0)						{ }

		Type type() const											{ return _type; }
		double num() const											{ return _number; }
		bool isNull() const											{ return _type == null; }
		const std::string& str() const									{ return _text; }
		const std::vector<JsonValue>& items() const						{ return _items; }
		const std::vector<std::string>& keys() const							{ return _keys; }

		/**
		 * append a value to an array
		 */
		void add(const JsonValue& v)								{ _items.push_back(v); }

		/**
		 * append a value to an object
		 */
		void add(const std::string& key, const JsonValue& v)				{ _keys.push_back(key); _items.push_back(v); }

		/**
		 * get value of an object, null if there is no such key
		 */
		const JsonValue& operator[] (const char *key) const;

		/**
		 * write as JSON
		 * @param res		string to append to
		 */
		void write(std::string& res) const;

		/**
		 * parse a JSON document
		 * @param doc		document
		 * @return			value; throws runtime_error if the document is no JSON
		 */
		static JsonValue parse(const std::string& doc);

		/**
		 * get a string as JSON, with quotes
		 */
		static std::string quote(const std::string& str)			{ std::string res; writeString(res, str); return res; }

		/**
		 * get a number as JSON, null if it is infinite or not defined
		 * @param n			number
		 * @param digits	significant digits / 0: as many as necessary for the exact value
		 */
		static std::string numText(double n, int digits = 0);

		/**
		 * test whether a string is valid UTF-8 and therefore written unchanged
		 */
		static bool isUtf8(const std::string& str);

	private:
		void parseValue(const std::string& doc, size_t& pos, int depth);
		static void writeString(std::string& res, const std::string& str);
		static std::string parseString(const std::string& doc, size_t& pos);
	};
}

#endif // JSONVALUE_HH
