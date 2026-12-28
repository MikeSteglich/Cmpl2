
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


#ifndef SERVERKEYS_HH
#define SERVERKEYS_HH

#include <string>

using namespace std;


namespace cmpl
{
	/**
	 * <code>ServerKeys</code> gives access to the API keys for the cmpl servers. The key for a server is taken from:
	 * 	1. the environment variable CMPL_API_KEY
	 * 	2. the settings file ~/.cmpl3/servers with one line "<url> <key>" per server, readable only by the user
	 * The line "default <url>" in the settings file names the server for the option -onServer.
	 * There is no command line option for the key, because command lines are visible to other users and stored in the history of the shell.
	 */
	class ServerKeys
	{
	public:
		/**
		 * get an url in a form which can be compared: with protocol, without / at the end, protocol and host in lower case
		 * @param url		url given by the user
		 * @return			url
		 */
		static string normUrl(const string& url);

		/**
		 * get key for a server
		 * @param url		url of the server in the form of normUrl()
		 * @param env		use also the environment variable
		 * @return			key / empty: no key known
		 */
		static string key(const string& url, bool env);

		/**
		 * ask for the key for a server (without echo), check it and store it in the settings file (an empty input deletes a stored key).
		 * The first stored server becomes the default server.
		 * @param url		url given by the user / empty: default server
		 * @return			key is stored or deleted
		 */
		static bool askAndSave(const string& url);

		/**
		 * get url of the default server
		 * @return			url in the form of normUrl() / empty: no default server
		 */
		static string defaultServer();

		/**
		 * set the default server or show it
		 * @param url		url given by the user / empty: only show the default server
		 * @return			default server is stored or shown
		 */
		static bool setDefault(const string& url);

		/**
		 * get name of the settings file
		 */
		static string fileName();

	private:
		/**
		 * store key for a server in the settings file
		 * @param url		url of the server in the form of normUrl()
		 * @param key		key / empty: delete it and also the default server if it is this one
		 */
		static void saveKey(const string& url, const string& key);

		/**
		 * replace lines in the settings file
		 * @param name		first word of the lines to remove: url in the form of normUrl() or SERVER_KEYS_DEFAULT
		 * @param line		new line / empty: only remove
		 */
		static void save(const string& name, const string& line);

		/**
		 * check whether the first word of a line in the settings file is the given name
		 */
		static bool isName(const string& word, const string& name);
	};
}

#endif // SERVERKEYS_HH
