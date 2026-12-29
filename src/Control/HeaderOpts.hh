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


#ifndef HEADEROPTS_HH
#define HEADEROPTS_HH

#include "CmdLineOptList.hh"


namespace cmpl
{
	class MainControl;

	/**
	 * <code>HeaderOpts</code> limits what the header of a cmpl file can do with command line options
	 */
	class HeaderOpts
	{
	public:
		/**
		 * Checks options from the header of a cmpl file. Options that are not allowed are reported and deleted from the list.
		 * @param ctrl			main object
		 * @param opts			command line options
		 */
		static void check(MainControl *ctrl, CmdLineOptList& opts);
	};
}

#endif // HEADEROPTS_HH
