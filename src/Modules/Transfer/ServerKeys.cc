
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


#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include <sys/stat.h>

#if defined(_WIN32) || defined(WIN32)
	#include <windows.h>
	#include <direct.h>
	#include <io.h>
#else
	#include <fcntl.h>
	#include <termios.h>
	#include <unistd.h>
#endif

#include "ServerKeys.hh"
#include "ServerConnection.hh"
#include "../../Control/StringStore.hh"


namespace cmpl
{
	// first word of the line for the default server in the settings file
	#define SERVER_KEYS_DEFAULT		"default"


	/**
	 * get an url in a form which can be compared: with protocol, without / at the end, protocol and host in lower case
	 * @param url		url given by the user
	 * @return			url
	 */
	string ServerKeys::normUrl(const string& url)
	{
		string u = StringStore::lrTrim(url);
		if (u.find("://") == string::npos)
			u = "https://" + u;

		while (!u.empty() && u[u.size() - 1] == '/')
			u.erase(u.size() - 1);

		size_t e = u.find('/', u.find("://") + 3);
		for (size_t i = 0; i < (e == string::npos ? u.size() : e); i++)
			u[i] = tolower((unsigned char) u[i]);

		return u;
	}

	/**
	 * get name of the settings file
	 */
	string ServerKeys::fileName()
	{
#if defined(_WIN32) || defined(WIN32)
		const char *home = getenv("USERPROFILE");
#else
		const char *home = getenv("HOME");
#endif
		return (home && *home ? string(home) + "/.cmpl3/servers" : string());
	}

	/**
	 * get key for a server
	 * @param url		url of the server in the form of normUrl()
	 * @param env		use also the environment variable
	 * @return			key / empty: no key known
	 */
	string ServerKeys::key(const string& url, bool env)
	{
		const char *e = (env ? getenv("CMPL_API_KEY") : NULL);
		if (e && *e)
			return StringStore::lrTrim(e);

		ifstream f(fileName().c_str());
		string line, u, k;
		while (getline(f, line)) {
			istringstream l(line);
			if (l >> u >> k && isName(u, url))
				return k;
		}

		return string();
	}

	/**
	 * get url of the default server
	 * @return			url in the form of normUrl() / empty: no default server
	 */
	string ServerKeys::defaultServer()
	{
		ifstream f(fileName().c_str());
		string line, u, d;
		while (getline(f, line)) {
			istringstream l(line);
			if (l >> u >> d && isName(u, SERVER_KEYS_DEFAULT))
				return normUrl(d);
		}

		return string();
	}

	/**
	 * check whether the first word of a line in the settings file is the given name
	 */
	bool ServerKeys::isName(const string& word, const string& name)
	{
		if (word[0] == '#')
			return false;
		if (word == SERVER_KEYS_DEFAULT || name == SERVER_KEYS_DEFAULT)
			return (word == name);
		return (normUrl(word) == name);
	}

	/**
	 * store key for a server in the settings file
	 * @param url		url of the server in the form of normUrl()
	 * @param key		key / empty: delete it and also the default server if it is this one
	 */
	void ServerKeys::saveKey(const string& url, const string& key)
	{
		save(url, key.empty() ? string() : url + " " + key);

		string def = defaultServer();
		if (key.empty() && def == url)
			save(SERVER_KEYS_DEFAULT, string());
		else if (!key.empty() && def.empty())
			save(SERVER_KEYS_DEFAULT, string(SERVER_KEYS_DEFAULT) + " " + url);
	}

	/**
	 * replace lines in the settings file
	 * @param name		first word of the lines to remove: url in the form of normUrl() or SERVER_KEYS_DEFAULT
	 * @param line		new line / empty: only remove
	 */
	void ServerKeys::save(const string& name, const string& line)
	{
		string fn = fileName();
		if (fn.empty())
			throw runtime_error("the home directory is not known");

		// keep all other lines
		string content, old, u;
		{
			ifstream f(fn.c_str());
			while (getline(f, old)) {
				istringstream l(old);
				if (!(l >> u) || !isName(u, name))
					content += old + "\n";
			}
		}
		if (!line.empty())
			content += line + "\n";

		string dir = fn.substr(0, fn.find_last_of('/'));
#if defined(_WIN32) || defined(WIN32)
		// the profile of a user is not readable by other users
		_mkdir(dir.c_str());
		ofstream f(fn.c_str());
		f << content;
		f.close();
		if (!f)
			throw runtime_error("cannot write " + fn);
#else
		mkdir(dir.c_str(), 0700);
		string tmp = fn + ".new";
		unlink(tmp.c_str());
		int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
		bool ok = (fd >= 0 && write(fd, content.data(), content.size()) == (ssize_t) content.size());
		if (fd >= 0 && close(fd) != 0)
			ok = false;
		if (!ok || rename(tmp.c_str(), fn.c_str()) != 0) {
			unlink(tmp.c_str());
			throw runtime_error("cannot write " + fn);
		}
#endif
	}

	/**
	 * check whether stdin is a terminal and not a file or a pipe
	 */
	static bool inputIsTerminal()
	{
#if defined(_WIN32) || defined(WIN32)
		DWORD mode;
		return (GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0);
#else
		return (isatty(STDIN_FILENO) != 0);
#endif
	}

	/**
	 * read a line from stdin without echo
	 */
	static string readHidden(const string& prompt)
	{
		string line;

#if defined(_WIN32) || defined(WIN32)
		HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
		DWORD mode;
		bool term = (GetConsoleMode(h, &mode) != 0);
		if (term)
			SetConsoleMode(h, mode & ~ENABLE_ECHO_INPUT);
#else
		struct termios t, old;
		bool term = (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &old) == 0);
		if (term) {
			t = old;
			t.c_lflag &= ~ECHO;
			tcsetattr(STDIN_FILENO, TCSAFLUSH, &t);
		}
#endif

		if (term)
			cout << prompt << flush;
		getline(cin, line);
		if (term)
			cout << endl;

#if defined(_WIN32) || defined(WIN32)
		if (term)
			SetConsoleMode(h, mode);
#else
		if (term)
			tcsetattr(STDIN_FILENO, TCSAFLUSH, &old);
#endif

		return StringStore::lrTrim(line);
	}

	/**
	 * ask for the key for a server (without echo), check it and store it in the settings file (an empty input deletes a stored key,
	 * after a question if the input comes from a terminal). The first stored server becomes the default server.
	 * @param url		url given by the user / empty: default server
	 * @return			key is stored or deleted, or there is nothing to delete, or the user wants to keep the key
	 */
	bool ServerKeys::askAndSave(const string& url)
	{
		string u = (url.empty() ? defaultServer() : normUrl(url));
		if (u.empty()) {
			cerr << "error: there is no default server yet: cmpl -url <server-url> -save-key" << endl;
			return false;
		}

		string k = readHidden("API key for " + u + " (is not displayed): ");

		if (k.find_first_of(" \t") != string::npos) {
			cerr << "error: an API key contains no spaces" << endl;
			return false;
		}

		if (k.empty()) {
			if (key(u, false).empty()) {
				cout << "There is no stored key for " << u << ", nothing is deleted." << endl;
				return true;
			}

			if (inputIsTerminal()) {
				string a;
				cout << "Delete the stored key for " << u << "? (y/N): " << flush;
				getline(cin, a);
				a = StringStore::lrTrim(a);
				if (a != "y" && a != "Y" && a != "yes") {
					cout << "The stored key is kept." << endl;
					return true;
				}
			}
		}
		else {
			try {
				ServerConnection con(u, k);
				con.info();
				cout << "The server accepts the key." << endl;
			}
			catch (ServerException& e) {
				if (e.httpCode() == 401) {
					cerr << "error: the key is not stored: " << e.what() << endl;
					return false;
				}
				cout << "The key could not be checked: " << e.what() << endl;
			}
		}

		try {
			saveKey(u, k);
		}
		catch (exception& e) {
			cerr << "error: " << e.what() << endl;
			return false;
		}

		cout << (k.empty() ? "Key deleted in " : "Key stored in ") << fileName() << endl;
		if (!k.empty() && defaultServer() == u)
			cout << "Default server for -onServer: " << u << endl;
		return true;
	}

	/**
	 * set the default server or show it
	 * @param url		url given by the user / empty: only show the default server
	 * @return			default server is stored or shown
	 */
	bool ServerKeys::setDefault(const string& url)
	{
		try {
			if (!url.empty())
				save(SERVER_KEYS_DEFAULT, string(SERVER_KEYS_DEFAULT) + " " + normUrl(url));
		}
		catch (exception& e) {
			cerr << "error: " << e.what() << endl;
			return false;
		}

		string u = defaultServer();
		if (u.empty()) {
			cerr << "error: there is no default server yet: cmpl -url <server-url> -save-key" << endl;
			return false;
		}

		cout << "Default server for -onServer: " << u << endl;
		return true;
	}
}
