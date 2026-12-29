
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
#include "../../Control/MainControl.hh"
#include "../../Control/StringStore.hh"


namespace cmpl
{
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

		if (!_tmpDir.create(false))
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
		_tmpDir.remove();

#if defined(_WIN32) || defined(WIN32)
		SetConsoleCtrlHandler(handleConsoleEvent, FALSE);
		if (g_signal)
			ExitProcess(1);
#else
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
		for (const char *f : { "answer", "header", "error" })
			remove(_tmpDir.file(f).c_str());

		string config = "url = " + curlQuote(_url + path)
			+ "output = " + curlQuote(_tmpDir.file("answer"))
			+ "dump-header = " + curlQuote(_tmpDir.file("header"))
			+ "stderr = " + curlQuote(_tmpDir.file("error"))
			+ "proto = \"=http,https\"\nsilent\nshow-error\ncompressed\nconnect-timeout = 15\nmax-time = " + to_string(maxTime) + "\n";
		if (!_key.empty())
			config += "header = " + curlQuote("X-API-Key: " + _key);
		// a header, because servers reject unknown fields of a request
		config += "header = " + curlQuote("X-CMPL-Client: cmpl/" + MainControl::versionText());

		if (body) {
			string b;
			body->write(b);
			ofstream f(_tmpDir.file("request").c_str(), ios_base::out | ios_base::binary);
			f << b;
			f.close();
			if (!f)
				throw ServerException("cannot write a temporary file in " + _tmpDir.path(), 0, false);

			config += "header = \"Content-Type: application/json\"\nheader = \"Expect:\"\ndata-binary = " + curlQuote("@" + _tmpDir.file("request"));
		}

		int ec = runCurl(config, breakable);
		remove(_tmpDir.file("request").c_str());
		if (breakable && interrupted())
			throw ServerException("interrupted", 0, false);
		if (ec == 127)
			throw ServerException("the program curl is needed for the connection to a CMPL server, please install it", 0, false);
		if (ec != 0) {
			string msg = StringStore::lrTrim(readFile(_tmpDir.file("error")));
			if (msg.compare(0, 6, "curl: ") == 0)
				msg = msg.substr(6);
			// 3, 60 etc.: wrong url or certificate, this does not change by itself
			bool retry = (ec == 5 || ec == 6 || ec == 7 || ec == 18 || ec == 28 || ec == 35 || ec == 52 || ec == 55 || ec == 56);
			throw ServerException("no connection to " + _url + ": " + (msg.empty() ? "curl exit code " + to_string(ec) : msg), 0, retry);
		}

		// the last status line counts, a proxy or "100 Continue" can cause others before it
		int code = 0;
		istringstream header(readFile(_tmpDir.file("header")));
		string line;
		while (getline(header, line)) {
			if (line.compare(0, 5, "HTTP/") == 0 && line.find(' ') != string::npos)
				code = atoi(line.c_str() + line.find(' '));
		}

		JsonValue res;
		bool json = true;
		try {
			res = JsonValue::parse(readFile(_tmpDir.file("answer")));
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
