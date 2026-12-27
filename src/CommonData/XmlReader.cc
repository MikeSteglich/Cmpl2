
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


#include "XmlReader.hh"
#include "../Control/StringStore.hh"


namespace cmpl
{
	/**
	 * go to the next start tag
	 * @return			false if there is no more one
	 */
	bool XmlReader::next()
	{
		const char *space = " \t\r\n";

		while ((_pos = _xml.find('<', _pos)) != string::npos) {
			_pos++;
			if (_pos >= _xml.size() || _xml[_pos] == '/' || _xml[_pos] == '?' || _xml[_pos] == '!')
				continue;

			size_t e = _xml.find_first_of(" \t\r\n/>", _pos);
			if (e == string::npos)
				break;

			_name = _xml.substr(_pos, e - _pos);
			_attrs.clear();
			_pos = e;

			// attributes: name="value"
			while ((_pos = _xml.find_first_not_of(space, _pos)) != string::npos && _xml[_pos] != '>') {
				if (_xml[_pos] == '/') {
					_pos++;
					continue;
				}

				size_t eq = _xml.find('=', _pos);
				size_t b = (eq == string::npos ? eq : _xml.find_first_of("\"'", eq));
				size_t c = (b == string::npos ? b : _xml.find(_xml[b], b + 1));
				if (c == string::npos)
					return false;

				string n = _xml.substr(_pos, eq - _pos);
				_attrs[n.substr(0, n.find_last_not_of(space) + 1)] = decode(_xml.substr(b + 1, c - b - 1));
				_pos = c + 1;
			}

			if (_pos == string::npos)
				return false;

			_pos++;
			return true;
		}

		_pos = _xml.size();
		return false;
	}

	/**
	 * get value of an attribute of the current tag, empty if not given
	 */
	string XmlReader::attr(const char *n) const
	{
		map<string, string>::const_iterator it = _attrs.find(n);
		return (it == _attrs.end() ? string() : it->second);
	}

	/**
	 * get text between the current tag and the following one
	 */
	string XmlReader::text() const
	{
		string t = _xml.substr(_pos, _xml.find('<', _pos) - _pos);
		return StringStore::lrTrim(decode(t));
	}

	/**
	 * replace the predefined entities
	 */
	string XmlReader::decode(const string& str)
	{
		if (str.find('&') == string::npos)
			return str;

		static const char *ent[][2] = { { "&lt;", "<" }, { "&gt;", ">" }, { "&quot;", "\"" }, { "&apos;", "'" }, { "&#10;", "\n" }, { "&amp;", "&" } };
		string res;
		size_t p = 0;

		while (p < str.size()) {
			size_t n = 1;
			if (str[p] == '&') {
				for (auto& e : ent) {
					string s(e[0]);
					if (str.compare(p, s.size(), s) == 0) {
						res += e[1];
						n = s.size();
						break;
					}
				}
				if (n > 1) {
					p += n;
					continue;
				}
			}
			res += str[p++];
		}

		return res;
	}
}
