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
 *  \file   Beagle/Core/Exception.cpp
 *  \brief  Source code of class Exception.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an exception with a message and an empty stack trace.
 *  \param inMessage Message describing the error.
 */
Exception::Exception(std::string inMessage) :
	mMessage(inMessage)
{ }


/*!
 *  \brief Writes the message and, in Debug builds, the stack trace.
 *  \param ioES Output stream (the standard error by default).
 *
 *  Writes the message between quotes, then, if the stack trace is not empty
 *  and `BEAGLE_NDEBUG` is not defined, `In:` and one numbered line per entry
 *  (function, file and line), innermost first. The text is wrapped at 80
 *  columns. Beagle::TargetedException overrides it to write the file and line
 *  of the \c throw first.
 */
void Exception::explain(std::ostream& ioES) throw()
{
	std::string lMessage = std::string("'") + mMessage + std::string("'");

#ifndef BEAGLE_NDEBUG
	if(!mStackTrace.empty()) {
		lMessage += "\nIn:";
		for(unsigned int i = 0; i < mStackTrace.size(); i++) {
			lMessage += std::string("\n") + uint2str(i) + std::string(": ") + mStackTrace[i].mName +
				std::string("\t(") + mStackTrace[i].mFilename + std::string(", line ") +
				int2str(mStackTrace[i].mLineNumber) + std::string(")");
		}
	}
#endif // BEAGLE_NDEBUG

	wrapString(lMessage);
	ioES << lMessage << std::endl
	     << std::flush;
}


/*!
 *  \brief Writes the exception and aborts the program.
 *  \param ioES Output stream (the standard error by default).
 *
 *  Writes getExceptionName(), then explain(), then calls \c abort(): the
 *  program ends with SIGABRT, not with an exit status.
 */
void Exception::terminate(std::ostream& ioES) throw()
{
	ioES << getExceptionName() << ":" << std::endl
	     << std::flush;
	explain(ioES);
	ioES << std::endl
	     << std::flush;
	abort();
}

/*!
 *  \brief  Returns the message, as required by \c std::exception.
 *  \return Pointer to the message held by the exception, valid until the
 *    message is changed or the exception destroyed.
 */
const char* Exception::what() const throw()
{
	return mMessage.c_str();
}
