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


#ifndef TMPDIR_HH
#define TMPDIR_HH

#include <string>

#if defined(_WIN32) || defined(WIN32)
	#include <windows.h>
#else
	#include <sys/types.h>
#endif

using namespace std;


namespace cmpl
{
	/**
	 * <code>TmpDir</code> is a private directory for the temporary files of one run. It is created in the directory for
	 * temporary files given by the environment (TMPDIR; Windows: TMP, TEMP), otherwise in /tmp.
	 *
	 * The directory and all files in it are deleted
	 *  - by remove() or the destructor,
	 *  - at the end of the process, also if it ends because of a fatal error,
	 *  - if a signal ends the process (SIGINT, SIGTERM, SIGHUP; Windows: Ctrl-C or closing the console), if this is requested in create(),
	 *  - by the next process which creates such a directory, if the process of this one was killed or has crashed.
	 *
	 * The process holds a lock for its directory. The operating system releases it with the end of the process in any case,
	 * so the directory of a running process is never deleted by another one.
	 */
	class TmpDir
	{
	public:
#if defined(_WIN32) || defined(WIN32)
		typedef HANDLE ProcessGroup;		///< job object
#else
		typedef pid_t ProcessGroup;			///< id of a process group, which is also the id of a child process
#endif

	private:
		string _path;						///< path without separator at the end / empty: not created
		bool _signals;						///< signals are handled for this directory
#if defined(_WIN32) || defined(WIN32)
		HANDLE _lock;						///< open lock file
#else
		int _fd;							///< the directory itself, opened and locked
#endif
		TmpDir *_next;						///< next existing directory of this process

		static TmpDir *_first;				///< all existing directories of this process

	public:
		/**
		 * constructor, does not create the directory
		 */
		TmpDir();

		/**
		 * destructor, deletes the directory
		 */
		~TmpDir()							{ remove(); }

		/**
		 * create the directory, and delete the directories which were left by processes that do not exist anymore
		 * @param signals	delete the directory also if a signal ends the process (only for one directory at the same time)
		 * @return			false if it is not possible
		 */
		bool create(bool signals);

		/**
		 * delete the directory with all files in it
		 */
		void remove();

		/**
		 * path of the directory without separator at the end, empty if it does not exist
		 */
		const string& path() const			{ return _path; }

		/**
		 * full name for a file in the directory. Only the names in fileNames (TmpDir.cc) can be used, because others
		 * are not deleted after a signal or by another process.
		 */
		string file(const char *name) const;

		/**
		 * set the processes which use the files. If a signal ends this process, they are ended before the files are deleted.
		 * @param group		processes / 0: none
		 */
		static void setProcessGroup(ProcessGroup group);

		/**
		 * block the signals which are handled for a directory, to be used around fork(). No effect under Windows.
		 * @param block		true: block, false: unblock
		 */
		static void blockSignals(bool block);

		/**
		 * set the handling of signals back to the default, to be used in a child process before exec(). No effect under Windows.
		 */
		static void resetSignals();

	private:
		// not copyable
		TmpDir(const TmpDir&);
		TmpDir& operator= (const TmpDir&);

		/**
		 * create the directory in a given directory
		 */
		bool createIn(const string& parent);

		/**
		 * delete directories left by processes that do not exist anymore
		 */
		static void removeOrphans(const string& parent);

		/**
		 * remove from the list of existing directories
		 */
		void unlist();

		/**
		 * delete all directories of this process, called at its end
		 */
		static void removeAll();
	};
}

#endif // TMPDIR_HH
