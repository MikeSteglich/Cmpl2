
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


#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>

#if defined(_WIN32) || defined(WIN32)
	#include <windows.h>
#else
	#include <sys/stat.h>
	#include <sys/wait.h>
	#include <unistd.h>
#endif

#include "ServerConnection.hh"
#include "../../Control/StringStore.hh"


namespace cmpl
{
	/************** JsonValue **********/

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
				// only counters and times are sent
				res += to_string((long long) _number);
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


	/************** signals **********/

	static volatile sig_atomic_t g_signal = 0;			///< signal that has arrived / 0: none

#if defined(_WIN32) || defined(WIN32)
	static BOOL WINAPI handleConsoleEvent(DWORD type)
	{
		if (type != CTRL_C_EVENT && type != CTRL_BREAK_EVENT && type != CTRL_CLOSE_EVENT)
			return FALSE;

		g_signal = 1;
		if (type == CTRL_CLOSE_EVENT)
			Sleep(3000);		// the process ends with the return of this function
		return TRUE;
	}
#else
	static volatile sig_atomic_t g_curlPid = 0;			///< process of curl if a signal may end it / 0: none

	static void handleSignal(int sig)
	{
		g_signal = sig;
		if (g_curlPid > 0)
			kill((pid_t) g_curlPid, SIGKILL);
	}
#endif

	/**
	 * user or operating system want to end the process
	 */
	bool ServerConnection::interrupted()
	{
		return g_signal != 0;
	}

	/**
	 * wait, but not longer than until interrupted() is set
	 * @param ms		time in milliseconds
	 */
	void ServerConnection::wait(int ms)
	{
		for (; ms > 0 && !interrupted(); ms -= 50) {
#if defined(_WIN32) || defined(WIN32)
			Sleep(50);
#else
			usleep(50000);
#endif
		}
	}


	/************** ServerConnection **********/

	/**
	 * constructor
	 * @param url		url of the server without / at the end
	 * @param key		API key / empty: none
	 */
	ServerConnection::ServerConnection(const string& url, const string& key): _url(url), _key(key)
	{
		for (unsigned char c : url + key) {
			if (c <= 0x20 || c == 0x7F)
				throw ServerException("the url or the API key contains spaces or control characters", 0, false);
		}
		if (url.compare(0, 8, "https://") != 0 && url.compare(0, 7, "http://") != 0)
			throw ServerException("the url has to start with https:// or http://", 0, false);

#if defined(_WIN32) || defined(WIN32)
		// the temp directory belongs to the user
		char tmp[MAX_PATH + 1];
		DWORD n = GetTempPathA(sizeof(tmp), tmp);
		for (int i = 0; n && i < 100 && _tmpDir.empty(); i++) {
			string dir = string(tmp) + "cmpl_" + to_string(GetCurrentProcessId()) + "_" + to_string(GetTickCount() + i);
			if (CreateDirectoryA(dir.c_str(), NULL))
				_tmpDir = dir;
		}
#else
		const char *t = getenv("TMPDIR");
		string dir = string(t && *t ? t : "/tmp") + "/cmpl_XXXXXX";
		vector<char> buf(dir.begin(), dir.end());
		buf.push_back('\0');
		if (mkdtemp(buf.data()))
			_tmpDir = buf.data();
#endif
		if (_tmpDir.empty())
			throw ServerException("cannot create a directory for temporary files", 0, false);

		g_signal = 0;
#if defined(_WIN32) || defined(WIN32)
		SetConsoleCtrlHandler(handleConsoleEvent, TRUE);
#else
		signal(SIGINT, handleSignal);
		signal(SIGTERM, handleSignal);
		signal(SIGHUP, handleSignal);
#endif
	}

	/**
	 * destructor
	 */
	ServerConnection::~ServerConnection()
	{
		for (const char *f : { "/request", "/answer", "/header", "/error" })
			remove((_tmpDir + f).c_str());

#if defined(_WIN32) || defined(WIN32)
		RemoveDirectoryA(_tmpDir.c_str());
		SetConsoleCtrlHandler(handleConsoleEvent, FALSE);
		if (g_signal)
			ExitProcess(1);
#else
		rmdir(_tmpDir.c_str());
		signal(SIGINT, SIG_DFL);
		signal(SIGTERM, SIG_DFL);
		signal(SIGHUP, SIG_DFL);
		if (g_signal)
			raise(g_signal);
#endif
	}

	/**
	 * quote a value for the configuration of curl
	 */
	static string curlQuote(const string& s)
	{
		string res = "\"";
		for (char c : s) {
			if (c == '"' || c == '\\')
				res += '\\';
			res += c;
		}
		return res + "\"\n";
	}

	/**
	 * read a whole file, empty if it does not exist
	 */
	static string readFile(const string& name)
	{
		ifstream f(name.c_str(), ios_base::in | ios_base::binary);
		return string((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
	}

	/**
	 * send a request
	 * @param path		path of the request
	 * @param body		body for POST / NULL: GET
	 * @param maxTime	maximal time in seconds
	 * @param breakable	give up the request if a signal arrives
	 * @return			answer; throws ServerException if the request was rejected or not possible
	 */
	JsonValue ServerConnection::request(const char *path, const JsonValue *body, int maxTime, bool breakable)
	{
		for (const char *f : { "/answer", "/header", "/error" })
			remove((_tmpDir + f).c_str());

		string config = "url = " + curlQuote(_url + path)
			+ "output = " + curlQuote(_tmpDir + "/answer")
			+ "dump-header = " + curlQuote(_tmpDir + "/header")
			+ "stderr = " + curlQuote(_tmpDir + "/error")
			+ "proto = \"=http,https\"\nsilent\nshow-error\ncompressed\nconnect-timeout = 15\nmax-time = " + to_string(maxTime) + "\n";
		if (!_key.empty())
			config += "header = " + curlQuote("X-API-Key: " + _key);

		if (body) {
			string b;
			body->write(b);
			ofstream f((_tmpDir + "/request").c_str(), ios_base::out | ios_base::binary);
			f << b;
			f.close();
			if (!f)
				throw ServerException("cannot write a temporary file in " + _tmpDir, 0, false);

			config += "header = \"Content-Type: application/json\"\nheader = \"Expect:\"\ndata-binary = " + curlQuote("@" + _tmpDir + "/request");
		}

		int ec = runCurl(config, breakable);
		remove((_tmpDir + "/request").c_str());
		if (breakable && interrupted())
			throw ServerException("interrupted", 0, false);
		if (ec == 127)
			throw ServerException("the program curl is needed for the connection to a CMPL server, please install it", 0, false);
		if (ec != 0) {
			string msg = StringStore::lrTrim(readFile(_tmpDir + "/error"));
			if (msg.compare(0, 6, "curl: ") == 0)
				msg = msg.substr(6);
			// 3, 60 etc.: wrong url or certificate, this does not change by itself
			bool retry = (ec == 5 || ec == 6 || ec == 7 || ec == 18 || ec == 28 || ec == 35 || ec == 52 || ec == 55 || ec == 56);
			throw ServerException("no connection to " + _url + ": " + (msg.empty() ? "curl exit code " + to_string(ec) : msg), 0, retry);
		}

		// the last status line counts, a proxy or "100 Continue" can cause others before it
		int code = 0;
		istringstream header(readFile(_tmpDir + "/header"));
		string line;
		while (getline(header, line)) {
			if (line.compare(0, 5, "HTTP/") == 0 && line.find(' ') != string::npos)
				code = atoi(line.c_str() + line.find(' '));
		}

		JsonValue res;
		bool json = true;
		try {
			res = JsonValue::parse(readFile(_tmpDir + "/answer"));
		}
		catch (runtime_error&) {
			json = false;
		}

		if (code != 200) {
			// answers of the cmpl server contain a message, others come from a proxy
			const string& msg = res["message"].str();
			throw ServerException(!msg.empty() ? msg : "unexpected answer of " + _url + " (HTTP " + to_string(code) + ")", code,
				code == 429 || code >= 500);
		}
		if (!json || res.type() != JsonValue::object)
			throw ServerException(_url + " is not a CMPL server", code, false);

		return res;
	}

	/**
	 * run curl
	 * @param config	configuration for curl
	 * @param breakable	end curl if a signal arrives
	 * @return			exit code of curl / 127: curl not found
	 */
	int ServerConnection::runCurl(const string& config, bool breakable)
	{
#if defined(_WIN32) || defined(WIN32)
		// not from the current directory
		char sys[MAX_PATH + 1];
		UINT n = GetSystemDirectoryA(sys, sizeof(sys));
		string curl = string(n ? sys : "C:\\Windows\\System32") + "\\curl.exe";
		if (GetFileAttributesA(curl.c_str()) == INVALID_FILE_ATTRIBUTES)
			return 127;

		SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
		HANDLE rd, wr;
		if (!CreatePipe(&rd, &wr, &sa, 0))
			return -1;
		SetHandleInformation(wr, HANDLE_FLAG_INHERIT, 0);
		HANDLE nul = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);

		STARTUPINFOA si;
		PROCESS_INFORMATION pi;
		ZeroMemory(&si, sizeof(si));
		si.cb = sizeof(si);
		si.dwFlags = STARTF_USESTDHANDLES;
		si.hStdInput = rd;
		si.hStdOutput = nul;
		si.hStdError = nul;

		// a process group of its own, so that Ctrl-C only reaches cmpl
		string cmd = "\"" + curl + "\" -q --config -";
		vector<char> cmdLine(cmd.begin(), cmd.end());
		cmdLine.push_back('\0');
		BOOL ok = CreateProcessA(curl.c_str(), cmdLine.data(), NULL, NULL, TRUE, CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, NULL, NULL, &si, &pi);
		CloseHandle(rd);
		CloseHandle(nul);
		if (!ok) {
			CloseHandle(wr);
			return 127;
		}

		DWORD written;
		WriteFile(wr, config.data(), (DWORD) config.size(), &written, NULL);
		CloseHandle(wr);

		while (WaitForSingleObject(pi.hProcess, 50) == WAIT_TIMEOUT) {
			if (breakable && interrupted())
				TerminateProcess(pi.hProcess, 1);
		}

		DWORD code = 1;
		GetExitCodeProcess(pi.hProcess, &code);
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return (int) code;
#else
		int fd[2];
		if (pipe(fd) != 0)
			return -1;

		pid_t pid = fork();
		if (pid < 0) {
			close(fd[0]);
			close(fd[1]);
			return -1;
		}

		if (pid == 0) {
			// a process group of its own, so that Ctrl-C only reaches cmpl
			setpgid(0, 0);
			signal(SIGINT, SIG_DFL);
			signal(SIGTERM, SIG_DFL);
			signal(SIGHUP, SIG_DFL);
			dup2(fd[0], STDIN_FILENO);
			if (fd[0] != STDIN_FILENO)
				close(fd[0]);
			close(fd[1]);
			if (!freopen("/dev/null", "w", stdout) || !freopen("/dev/null", "w", stderr))
				_exit(126);
			execlp("curl", "curl", "-q", "--config", "-", (char *) NULL);
			_exit(127);
		}

		if (breakable) {
			g_curlPid = pid;
			if (interrupted())
				kill(pid, SIGKILL);
		}

		close(fd[0]);
		signal(SIGPIPE, SIG_IGN);		// if there is no curl
		for (size_t p = 0; p < config.size(); ) {
			ssize_t w = write(fd[1], config.data() + p, config.size() - p);
			if (w <= 0) {
				if (w < 0 && errno == EINTR)
					continue;
				break;
			}
			p += w;
		}
		close(fd[1]);
		signal(SIGPIPE, SIG_DFL);

		int status = 0;
		pid_t r;
		do {
			r = waitpid(pid, &status, 0);
		} while (r < 0 && errno == EINTR);
		g_curlPid = 0;

		return (r == pid && WIFEXITED(status) ? WEXITSTATUS(status) : -1);
#endif
	}
}
