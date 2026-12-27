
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


#ifndef XMLREADER_HH
#define XMLREADER_HH

#include <map>
#include <string>

using namespace std;


namespace cmpl
{
	/**
	 * <code>XmlReader</code> iterates over the start tags of the XML documents written by cmpl (CmplSolutions, CmplMessages).
	 * It is no general XML parser: no CDATA sections, no DTD, no entities beside the predefined ones.
	 */
	class XmlReader
	{
	private:
		const string& _xml;					///< document
		size_t _pos;						///< current position in <code>_xml</code>
		string _name;						///< name of the current tag
		map<string, string> _attrs;			///< attributes of the current tag

	public:
		/**
		 * constructor
		 * @param xml		document, must exist as long as this object
		 */
		XmlReader(const string& xml): _xml(xml), _pos(0)		{ }

		/**
		 * go to the next start tag
		 * @return			false if there is no more one
		 */
		bool next();

		/**
		 * get name of the current tag
		 */
		const string& name() const								{ return _name; }

		/**
		 * get value of an attribute of the current tag, empty if not given
		 */
		string attr(const char *n) const;

		/**
		 * get text between the current tag and the following one
		 */
		string text() const;

	private:
		/**
		 * replace the predefined entities
		 */
		static string decode(const string& str);
	};
}

#endif // XMLREADER_HH
