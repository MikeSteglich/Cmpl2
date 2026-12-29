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


#include "TmpDir.hh"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#if !defined(_WIN32) && !defined(WIN32)
	#include <dirent.h>
	#include <fcntl.h>
	#include <time.h>
	#include <unistd.h>
	#include <sys/file.h>
	#include <sys/stat.h>
	#include <sys/wait.h>
#endif


namespace cmpl
{
	// start of the name of all directories
#define TMPDIR_PREFIX		"cmpl-run-"

	// all files which can be in the directory; a left directory with any other file in it is not touched
	static const char * const fileNames[] = {
		"instance.mps", "instance.nl", "instance.col", "instance.row", "instance.sol", "instance.json", "instance.cmd",		// Solver
		"request", "answer", "header", "error",																// ServerConnection
	};

	static bool isKnownFile(const char *name)
	{
		for (const char *f : fileNames) {
			if (strcmp(f, name) == 0)
				return true;
		}
		return false;
	}

	TmpDir *TmpDir::_first = NULL;


	/************** handling of signals **********/

#if defined(_WIN32) || defined(WIN32)

#define LOCK_FILE			"lock"

	// data for the console handler, which runs in its own thread
	static char g_path[MAX_PATH + 32];					///< directory
	static HANDLE volatile g_lock = NULL;				///< lock file of the directory
	static HANDLE volatile g_group = NULL;				///< processes using the files

	static void deleteFiles(const char *path)
	{
		char name[MAX_PATH + 64];
		for (const char *f : fileNames) {
			snprintf(name, sizeof(name), "%s\\%s", path, f);
			DeleteFileA(name);
		}
	}

	static BOOL WINAPI handleConsoleEvent(DWORD type)
	{
		if (g_group)
			TerminateJobObject(g_group, 1);
		HANDLE lock = InterlockedExchangePointer((PVOID volatile *) &g_lock, NULL);
		if (lock)
			CloseHandle(lock);

		// files cannot be deleted until the processes have really ended
		for (int i = 0; i < 40; i++) {
			char name[MAX_PATH + 64];
			snprintf(name, sizeof(name), "%s\\%s", g_path, LOCK_FILE);
			deleteFiles(g_path);
			DeleteFileA(name);
			if (RemoveDirectoryA(g_path) || GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND)
				break;
			Sleep(50);
		}

		// the default handler ends the process
		return FALSE;
	}

	void TmpDir::setProcessGroup(ProcessGroup group)
	{
		g_group = group;
	}

	void TmpDir::blockSignals(bool block)		{ }
	void TmpDir::resetSignals()					{ }

#else

	static const int handledSignals[] = { SIGINT, SIGTERM, SIGHUP };

	// data for the signal handler
	static char g_path[4096];							///< directory
	static volatile sig_atomic_t g_fd = -1;				///< the opened directory / -1: none
	static volatile sig_atomic_t g_group = 0;			///< processes using the files / 0: none

	/**
	 * wait until all processes of the group have ended
	 * @param ms		maximal time in milliseconds
	 */
	static bool waitForGroup(pid_t group, int ms)
	{
		for (;; ms -= 10) {
			waitpid(group, NULL, WNOHANG);
			if (kill(-group, 0) == -1)
				return true;
			if (ms <= 0)
				return false;
			struct timespec t = { 0, 10000000 };
			nanosleep(&t, NULL);
		}
	}

	/**
	 * end the processes using the files, delete the directory, and then end this process in the usual way.
	 * Only functions which are allowed in a signal handler can be used here.
	 */
	static void handleSignal(int sig)
	{
		if (g_group > 0) {
			// SCIP for example only stops the search and wants to write the solution
			pid_t group = (pid_t) g_group;
			kill(-group, sig);
			if (!waitForGroup(group, 1000)) {
				kill(-group, SIGKILL);
				waitForGroup(group, 1000);
			}
		}

		if (g_fd >= 0) {
			for (const char *f : fileNames)
				unlinkat(g_fd, f, 0);
			rmdir(g_path);
		}

		signal(sig, SIG_DFL);
		raise(sig);				// arrives at the end of this function, because it is blocked here
	}

	static sigset_t handledSet()
	{
		sigset_t set;
		sigemptyset(&set);
		for (int sig : handledSignals)
			sigaddset(&set, sig);
		return set;
	}

	void TmpDir::setProcessGroup(ProcessGroup group)
	{
		g_group = group;
	}

	void TmpDir::blockSignals(bool block)
	{
		sigset_t set = handledSet();
		sigprocmask(block ? SIG_BLOCK : SIG_UNBLOCK, &set, NULL);
	}

	void TmpDir::resetSignals()
	{
		for (int sig : handledSignals) {
			struct sigaction act;
			if (sigaction(sig, NULL, &act) == 0 && act.sa_handler == handleSignal)
				signal(sig, SIG_DFL);
		}
	}

#endif


	/************** TmpDir **********/

	/**
	 * constructor, does not create the directory
	 */
	TmpDir::TmpDir(): _signals(false), _next(NULL)
	{
#if defined(_WIN32) || defined(WIN32)
		_lock = NULL;
#else
		_fd = -1;
#endif
	}

	/**
	 * full name for a file in the directory
	 */
	string TmpDir::file(const char *name) const
	{
#if defined(_WIN32) || defined(WIN32)
		return _path + "\\" + name;
#else
		return _path + "/" + name;
#endif
	}

	/**
	 * delete all directories of this process, called at its end
	 */
	void TmpDir::removeAll()
	{
		while (_first)
			_first->remove();
	}

#if defined(_WIN32) || defined(WIN32)
	/**
	 * get the path for temporary files as short path (8.3), if it contains other characters than ASCII
	 * @return			empty if this is not necessary or if there is no short path with only ASCII characters
	 */
	static string asciiTempPath()
	{
		auto isAscii = [](const wchar_t *s) {
			for (; *s; s++)
				if (*s > 126)
					return false;
			return true;
		};

		wchar_t tmp[MAX_PATH + 1], shortTmp[MAX_PATH + 1];
		DWORD n = GetTempPathW(MAX_PATH + 1, tmp);
		if (!n || n > MAX_PATH || isAscii(tmp))
			return "";
		n = GetShortPathNameW(tmp, shortTmp, MAX_PATH + 1);
		if (!n || n > MAX_PATH || !isAscii(shortTmp))
			return "";

		string res;
		for (const wchar_t *s = shortTmp; *s; s++)
			res += (char) *s;
		if (res.back() != '\\')
			res += '\\';
		return res;
	}
#endif

	/**
	 * create the directory, and delete the directories which were left by processes that do not exist anymore
	 * @param signals	delete the directory also if a signal ends the process (only for one directory at the same time)
	 * @return			false if it is not possible
	 */
	bool TmpDir::create(bool signals)
	{
		remove();

#if defined(_WIN32) || defined(WIN32)
		// not every solver can use a path with other characters than ASCII (e.g. the name of the user), the short path avoids them
		string shortTmp = asciiTempPath();
		if (shortTmp.empty() || !createIn(shortTmp)) {
			char tmp[MAX_PATH + 1];
			DWORD n = GetTempPathA(sizeof(tmp), tmp);
			if (!n || n >= sizeof(tmp) || !createIn(tmp))
				return false;
		}
#else
		// the path is part of command lines for the solvers and has to remain valid if the current directory changes
		const char *t = getenv("TMPDIR");
		if (!(t && *t == '/' && !strpbrk(t, "\"$`\\%\n") && createIn(string(t) + "/")) && !createIn("/tmp/"))
			return false;
#endif

		// a fatal error ends the process without the destructor
		static bool atEnd = false;
		if (!atEnd) {
			atexit(removeAll);
			atEnd = true;
		}
		_next = _first;
		_first = this;

		if (signals) {
			_signals = true;
			snprintf(g_path, sizeof(g_path), "%s", _path.c_str());
#if defined(_WIN32) || defined(WIN32)
			g_lock = _lock;
			SetConsoleCtrlHandler(handleConsoleEvent, TRUE);
#else
			g_fd = _fd;
			struct sigaction act;
			memset(&act, 0, sizeof(act));
			act.sa_handler = handleSignal;
			act.sa_mask = handledSet();
			for (int sig : handledSignals) {
				struct sigaction old;
				// nohup
				if (sig == SIGHUP && sigaction(sig, NULL, &old) == 0 && old.sa_handler == SIG_IGN)
					continue;
				sigaction(sig, &act, NULL);
			}
#endif
		}

		return true;
	}


#if defined(_WIN32) || defined(WIN32)

	bool TmpDir::createIn(const string& parent)
	{
		removeOrphans(parent);

		for (int i = 0; i < 100; i++) {
			string dir = parent + TMPDIR_PREFIX + to_string(GetCurrentProcessId()) + "-" + to_string(GetTickCount() + i);
			if (dir.size() >= MAX_PATH - 20 || !CreateDirectoryA(dir.c_str(), NULL))
				continue;

			// nobody else can open or delete the lock file as long as it is open here
			HANDLE lock = CreateFileA((dir + "\\" LOCK_FILE).c_str(), GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
			if (lock == INVALID_HANDLE_VALUE) {
				// the empty directory was just deleted by another process
				RemoveDirectoryA(dir.c_str());
				continue;
			}

			_path = dir;
			_lock = lock;
			return true;
		}
		return false;
	}

	void TmpDir::removeOrphans(const string& parent)
	{
		WIN32_FIND_DATAA fd;
		vector<string> dirs;
		HANDLE h = FindFirstFileA((parent + TMPDIR_PREFIX "*").c_str(), &fd);
		if (h == INVALID_HANDLE_VALUE)
			return;
		do {
			if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
				dirs.push_back(parent + fd.cFileName);
		} while (FindNextFileA(h, &fd));
		FindClose(h);

		for (const string& dir : dirs) {
			bool foreign = false;
			h = FindFirstFileA((dir + "\\*").c_str(), &fd);
			if (h == INVALID_HANDLE_VALUE)
				continue;
			do {
				string name = fd.cFileName;
				if (name != "." && name != ".." && name != LOCK_FILE && !isKnownFile(name.c_str()))
					foreign = true;
			} while (FindNextFileA(h, &fd));
			FindClose(h);

			// deleting the lock file fails as long as the process exists
			if (!foreign) {
				if (DeleteFileA((dir + "\\" LOCK_FILE).c_str()))
					deleteFiles(dir.c_str());
				RemoveDirectoryA(dir.c_str());		// only possible if empty
			}
		}
	}

	void TmpDir::remove()
	{
		if (_path.empty())
			return;

		if (_signals) {
			SetConsoleCtrlHandler(handleConsoleEvent, FALSE);
			_lock = InterlockedExchangePointer((PVOID volatile *) &g_lock, NULL);
			_signals = false;
		}

		WIN32_FIND_DATAA fd;
		HANDLE h = FindFirstFileA((_path + "\\*").c_str(), &fd);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && strcmp(fd.cFileName, LOCK_FILE) != 0)
					DeleteFileA((_path + "\\" + fd.cFileName).c_str());
			} while (FindNextFileA(h, &fd));
			FindClose(h);
		}
		if (_lock)
			CloseHandle(_lock);
		_lock = NULL;
		DeleteFileA((_path + "\\" LOCK_FILE).c_str());
		RemoveDirectoryA(_path.c_str());
		unlist();
	}

#else

	/**
	 * whether a path is still the opened directory
	 */
	static bool isSameDir(int fd, const string& path)
	{
		struct stat a, b;
		return fstat(fd, &a) == 0 && lstat(path.c_str(), &b) == 0 && a.st_dev == b.st_dev && a.st_ino == b.st_ino;
	}

	/**
	 * names of all files in an opened directory
	 */
	static vector<string> filesInDir(int fd)
	{
		vector<string> res;
		int fd2 = openat(fd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
		DIR *d = (fd2 >= 0 ? fdopendir(fd2) : NULL);
		if (!d) {
			if (fd2 >= 0)
				close(fd2);
			return res;
		}
		while (struct dirent *e = readdir(d)) {
			if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0)
				res.push_back(e->d_name);
		}
		closedir(d);
		return res;
	}

	bool TmpDir::createIn(const string& parent)
	{
		if (parent.size() >= sizeof(g_path) - 64)
			return false;

		removeOrphans(parent);

		for (int i = 0; i < 100; i++) {
			string dir = parent + TMPDIR_PREFIX "XXXXXX";
			vector<char> buf(dir.begin(), dir.end());
			buf.push_back('\0');
			if (!mkdtemp(buf.data()))
				return false;
			dir = buf.data();

			int fd = open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
			if (fd < 0) {
				if (errno == ENOENT)
					continue;
				rmdir(dir.c_str());
				return false;
			}

			// another process can take the new directory for a left one as long as it is not locked, then try the next name;
			// if the file system knows no locks, then this holds for the other process too and it does not delete anything
			bool taken = (flock(fd, LOCK_EX | LOCK_NB) != 0 && errno == EWOULDBLOCK);
			if (taken || !isSameDir(fd, dir)) {
				close(fd);
				continue;
			}

			_path = dir;
			_fd = fd;
			return true;
		}
		return false;
	}

	void TmpDir::removeOrphans(const string& parent)
	{
		DIR *d = opendir(parent.c_str());
		if (!d)
			return;
		vector<string> dirs;
		while (struct dirent *e = readdir(d)) {
			if (strncmp(e->d_name, TMPDIR_PREFIX, strlen(TMPDIR_PREFIX)) == 0)
				dirs.push_back(parent + e->d_name);
		}
		closedir(d);

		for (const string& dir : dirs) {
			int fd = open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
			if (fd < 0)
				continue;

			// only own directories, and only if the process which had locked it does not exist anymore
			struct stat st;
			if (fstat(fd, &st) == 0 && st.st_uid == geteuid() && flock(fd, LOCK_EX | LOCK_NB) == 0 && isSameDir(fd, dir)) {
				bool foreign = false;
				for (const string& f : filesInDir(fd))
					foreign = foreign || !isKnownFile(f.c_str());
				if (!foreign) {
					for (const char *f : fileNames)
						unlinkat(fd, f, 0);
					rmdir(dir.c_str());
				}
			}
			close(fd);
		}
	}

	void TmpDir::remove()
	{
		if (_path.empty())
			return;

		for (const string& f : filesInDir(_fd))
			unlinkat(_fd, f.c_str(), 0);
		rmdir(_path.c_str());

		if (_signals) {
			resetSignals();
			g_fd = -1;
			_signals = false;
		}
		close(_fd);
		_fd = -1;
		unlist();
	}

#endif

	/**
	 * remove from the list of existing directories
	 */
	void TmpDir::unlist()
	{
		_path.clear();
		for (TmpDir **p = &_first; *p; p = &(*p)->_next) {
			if (*p == this) {
				*p = _next;
				break;
			}
		}
		_next = NULL;
	}
}
