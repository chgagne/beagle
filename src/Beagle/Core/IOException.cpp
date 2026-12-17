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
 *  \file   Beagle/Core/IOException.cpp
 *  \brief  Implementation of class IOException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an IOException with a message.
 *  \param inMessage Message explaining the exception.
 *  \param inFileName Name of the C++ source file that throws (`__FILE__`).
 *  \param inLineNumber Line of that file (`__LINE__`).
 */
IOException::IOException(std::string  inMessage,
                         std::string  inFileName,
                         unsigned int inLineNumber) :
	TargetedException(inMessage, inFileName, inLineNumber)
{ }


/*!
 *  \brief Constructs an IOException about an XML node.
 *  \param inIter XML node being read; its value (the tag name of an element)
 *    is named in the message.
 *  \param inMessage Message explaining the exception.
 *  \param inFileName Name of the C++ source file that throws (`__FILE__`).
 *  \param inLineNumber Line of that file (`__LINE__`).
 *
 *  The message is "Error with XML node '<value>': " followed by \p inMessage.
 */
IOException::IOException(const Beagle::XML::Node& inIter,
                         std::string              inMessage,
                         std::string              inFileName,
                         unsigned int             inLineNumber) :
	TargetedException("", inFileName, inLineNumber)
{
	Beagle_StackTraceBeginM();
	std::ostringstream lOSS;
	lOSS << "Error with XML node '" << inIter.getValue();
	lOSS << "': " << inMessage;
	setMessage(lOSS.str());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the name of the exception.
 *  \return The string "Beagle::IOException".
 */
const char* IOException::getExceptionName() const throw()
{
	return "Beagle::IOException";
}
