/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/RegisterReadOp.cpp
 *  \brief  Source code of class RegisterReadOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#ifdef BEAGLE_HAVE_LIBZ
#include "gzstream.h"
#else
#include <fstream>
#endif // BEAGLE_HAVE_LIBZ

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a register reading operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
RegisterReadOp::RegisterReadOp(std::string inName) :
	Beagle::Operator(inName),
	mReadingInterval(NULL)
{ }


/*!
 *  \brief Registers the reading interval and the file name.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers `ec.conf.readinterval` (UInt, default 0) and `ec.conf.reread.file`
 *  (String, default empty), or takes the existing entries, and declares
 *  `ec.conf.file` as the legacy name of `ec.conf.reread.file` for configuration
 *  files.
 */
void RegisterReadOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle::Operator::registerParams(ioSystem);

	{
		std::ostringstream lOSS;
		lOSS << "Interval between each register read, in number of generations. ";
		lOSS << "The name of the register file is specified by parameter ";
		lOSS << "'ec.conf.reread.file'. When zero, the register is never reread.";
		Register::Description lDescription(
			"Register reading interval",
			"UInt",
			"0",
			lOSS.str());
		mReadingInterval = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.conf.readinterval", new UInt(0), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Name of the configuration file whose Register elements are reread ";
		lOSS << "every 'ec.conf.readinterval' generations. A typical configuration ";
		lOSS << "file can be created with the command-line option '-OBdump'. ";
		lOSS << "Before Open BEAGLE 4.0 this key was 'ec.conf.file', which is still ";
		lOSS << "accepted in a configuration file; on the command line, ";
		lOSS << "'-OBec.conf.file' stands for '-OBconf'.";
		Register::Description lDescription(
			"Configuration file reread",
			"String",
			"''",
			lOSS.str());
		mFileName = castHandleT<String>(
			ioSystem.getRegister().insertEntry("ec.conf.reread.file", new String(""), lDescription));
		// The legacy key, read from a configuration file, sets the new one.
		ioSystem.getRegister().aliasLegacyKey("ec.conf.reread.file", "ec.conf.file");
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Rereads the register from the file when the generation calls for it.
 *  \param ioDeme Deme being processed; not used.
 *  \param ioContext Evolution context; its generation and deme index decide
 *    whether the file is read, and its system's register receives the values.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *  \throw Beagle::IOException If the file is not well-formed XML or a value does
 *    not parse as its type.
 *
 *  See the class description for when the file is read.
 */
void RegisterReadOp::operate(Deme& /*ioDeme*/, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	int         lInterval = mReadingInterval->getWrappedValue();
	int         lGeneration = ioContext.getGeneration();
	std::string lFileName = mFileName->getWrappedValue();
	if(lInterval == 0 || lGeneration == 0 || lGeneration % lInterval != 0) return;
	if(ioContext.getDemeIndex() != 0 || lFileName == "") return;

#ifdef BEAGLE_HAVE_LIBZ
	igzstream lStream(lFileName.c_str());
#else // BEAGLE_HAVE_LIBZ
	std::ifstream lStream(lFileName.c_str());
#endif // BEAGLE_HAVE_LIBZ
	if(lStream.good() == false) {
		throw Beagle_RunTimeExceptionM(std::string("Could not open file '") + lFileName + "'");
	}
	Beagle_LogInfoM(
		ioContext.getSystem().getLogger(),
		std::string("Reading system in file '") + lFileName + "'");
	Beagle::XML::Document lDocument(lStream, lFileName);
	lStream.close();
	Beagle::XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPos = lFinder.find("/Beagle//Register");
	while(lPos) {
		ioContext.getSystem().getRegister().readWithSystem(lPos, ioContext.getSystem());
		lPos = lFinder.findNext();
	}

	Beagle_StackTraceEndM();
}
