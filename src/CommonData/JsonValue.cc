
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
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#include "JsonValue.hh"

using namespace std;


namespace cmpl
{
	/**
	 * get value of an object, null if there is no such key
	 */
	const JsonValue& JsonValue::operator[] (const char *key) const
	{
		static const JsonValue none;

		for (size_t i = 0; i < _keys.size(); i++) {
			if (_keys[i] == key)
				return _items[i];
		}

		return none;
	}

	/**
	 * write as JSON
	 * @param res		string to append to
	 */
	void JsonValue::write(string& res) const
	{
		switch (_type) {
			case null:
				res += "null";
				break;

			case boolean:
				res += (_number ? "true" : "false");
				break;

			case number:
				res += numText(_number);
				break;

			case text:
				writeString(res, _text);
				break;

			case array:
			case object:
				res += (_type == array ? '[' : '{');
				for (size_t i = 0; i < _items.size(); i++) {
					if (i)
						res += ',';
					if (_type == object) {
						writeString(res, _keys[i]);
						res += ':';
					}
					_items[i].write(res);
				}
				res += (_type == array ? ']' : '}');
				break;
		}
	}

	/**
	 * get a number as JSON, null if it is infinite or not defined
	 * @param n			number
	 * @param digits	significant digits / 0: as many as necessary for the exact value
	 */
	string JsonValue::numText(double n, int digits)
	{
		if (!isfinite(n))
			return "null";
		if (n == 0)
			return "0";		// also for -0

		char buf[40];
		for (int d = (digits > 0 ? min(digits, 17) : 15); ; d++) {
			snprintf(buf, sizeof(buf), "%.*g", d, n);
			if (digits > 0 || d >= 17 || strtod(buf, NULL) == n)
				return buf;
		}
	}

	/**
	 * get length of the UTF-8 character at a position / 0: no valid UTF-8
	 */
	static size_t utf8Length(const string& s, size_t p)
	{
		unsigned char c = s[p];
		size_t n = (c < 0x80 ? 1 : (c >= 0xC2 && c < 0xE0 ? 2 : (c >= 0xE0 && c < 0xF0 ? 3 : (c >= 0xF0 && c < 0xF5 ? 4 : 0))));
		if (!n || p + n > s.size())
			return 0;

		for (size_t i = 1; i < n; i++) {
			if ((s[p + i] & 0xC0) != 0x80)
				return 0;
		}

		// overlong forms, surrogates and values above U+10FFFF
		unsigned char d = (n > 1 ? s[p + 1] : 0);
		if ((c == 0xE0 && d < 0xA0) || (c == 0xED && d >= 0xA0) || (c == 0xF0 && d < 0x90) || (c == 0xF4 && d >= 0x90))
			return 0;

		return n;
	}

	/**
	 * test whether a string is valid UTF-8 and therefore written unchanged
	 */
	bool JsonValue::isUtf8(const string& str)
	{
		for (size_t i = 0, n; i < str.size(); i += n) {
			if (!(n = utf8Length(str, i)))
				return false;
		}
		return true;
	}

	/**
	 * write a string as JSON, bytes which are no valid UTF-8 are taken as Latin-1
	 */
	void JsonValue::writeString(string& res, const string& str)
	{
		res += '"';
		for (size_t i = 0; i < str.size(); ) {
			unsigned char c = str[i];
			if (c == '"' || c == '\\') {
				res += '\\';
				res += c;
				i++;
			}
			else if (c == '\n') {
				res += "\\n";
				i++;
			}
			else if (c < 0x20) {
				char buf[8];
				snprintf(buf, sizeof(buf), "\\u%04x", c);
				res += buf;
				i++;
			}
			else {
				size_t n = utf8Length(str, i);
				if (n) {
					res.append(str, i, n);
					i += n;
				}
				else {
					res += (char) (0xC0 | (c >> 6));
					res += (char) (0x80 | (c & 0x3F));
					i++;
				}
			}
		}
		res += '"';
	}

	/**
	 * skip white spaces
	 */
	static void skipSpace(const string& doc, size_t& pos)
	{
		pos = doc.find_first_not_of(" \t\r\n", pos);
		if (pos == string::npos)
			throw runtime_error("unexpected end of the JSON document");
	}

	/**
	 * parse four hex digits
	 */
	static unsigned parseHex(const string& doc, size_t pos)
	{
		if (pos + 4 > doc.size() || doc.find_first_not_of("0123456789abcdefABCDEF", pos) < pos + 4)
			throw runtime_error("wrong character in the JSON document");
		return (unsigned) strtoul(doc.substr(pos, 4).c_str(), NULL, 16);
	}

	/**
	 * parse a string
	 * @param doc		document
	 * @param pos		position of the starting quote, returns position after the closing quote
	 * @return			string
	 */
	string JsonValue::parseString(const string& doc, size_t& pos)
	{
		string res;
		pos++;

		while (true) {
			size_t e = doc.find_first_of("\"\\", pos);
			if (e == string::npos || e + 1 >= doc.size() + (doc[e] == '"'))
				throw runtime_error("unexpected end of the JSON document");

			res.append(doc, pos, e - pos);
			pos = e + 1;
			if (doc[e] == '"')
				return res;

			char c = doc[pos++];
			switch (c) {
				case 'n': res += '\n'; break;
				case 't': res += '\t'; break;
				case 'r': res += '\r'; break;
				case 'b': res += '\b'; break;
				case 'f': res += '\f'; break;
				case 'u': {
					unsigned long u = parseHex(doc, pos);
					pos += 4;
					if (u >= 0xD800 && u < 0xDC00 && doc.compare(pos, 2, "\\u") == 0) {
						unsigned long l = parseHex(doc, pos + 2);
						if (l >= 0xDC00 && l < 0xE000) {
							u = 0x10000 + ((u - 0xD800) << 10) + (l - 0xDC00);
							pos += 6;
						}
					}

					if (u < 0x80)
						res += (char) u;
					else {
						if (u < 0x800)
							res += (char) (0xC0 | (u >> 6));
						else {
							if (u < 0x10000)
								res += (char) (0xE0 | (u >> 12));
							else {
								res += (char) (0xF0 | (u >> 18));
								res += (char) (0x80 | ((u >> 12) & 0x3F));
							}
							res += (char) (0x80 | ((u >> 6) & 0x3F));
						}
						res += (char) (0x80 | (u & 0x3F));
					}
					break;
				}
				default: res += c;
			}
		}
	}

	/**
	 * parse a value
	 * @param doc		document
	 * @param pos		start position, returns position after the value
	 * @param depth		nesting depth
	 */
	void JsonValue::parseValue(const string& doc, size_t& pos, int depth)
	{
		if (depth > 50)
			throw runtime_error("JSON document nested too deep");

		skipSpace(doc, pos);
		char c = doc[pos];

		if (c == '"') {
			_type = text;
			_text = parseString(doc, pos);
		}
		else if (c == '{' || c == '[') {
			_type = (c == '{' ? object : array);
			char close = (c == '{' ? '}' : ']');
			pos++;
			skipSpace(doc, pos);
			if (doc[pos] == close) {
				pos++;
				return;
			}

			while (true) {
				if (_type == object) {
					skipSpace(doc, pos);
					if (doc[pos] != '"')
						throw runtime_error("key expected in the JSON document");
					_keys.push_back(parseString(doc, pos));
					skipSpace(doc, pos);
					if (doc[pos++] != ':')
						throw runtime_error("':' expected in the JSON document");
				}

				_items.push_back(JsonValue());
				_items.back().parseValue(doc, pos, depth + 1);

				skipSpace(doc, pos);
				c = doc[pos++];
				if (c == close)
					return;
				if (c != ',')
					throw runtime_error("',' expected in the JSON document");
			}
		}
		else if (doc.compare(pos, 4, "null") == 0) {
			pos += 4;
		}
		else if (doc.compare(pos, 4, "true") == 0 || doc.compare(pos, 5, "false") == 0) {
			_type = boolean;
			_number = (c == 't' ? 1 : 0);
			pos += (c == 't' ? 4 : 5);
		}
		else {
			size_t e = doc.find_first_not_of("+-0123456789.eE", pos);
			if (e == pos)
				throw runtime_error("wrong value in the JSON document");
			_type = number;
			_number = strtod(doc.substr(pos, e - pos).c_str(), NULL);
			pos = (e == string::npos ? doc.size() : e);
		}
	}

	/**
	 * parse a JSON document
	 * @param doc		document
	 * @return			value; throws runtime_error if the document is no JSON
	 */
	JsonValue JsonValue::parse(const string& doc)
	{
		JsonValue res;
		size_t pos = 0;
		res.parseValue(doc, pos, 0);
		return res;
	}
}
