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
 *  \file   Beagle/Core/TargetedException.cpp
 *  \brief  Source code of class TargetedException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the exception with a message and a source location.
 *  \param inMessage Message explaining the error.
 *  \param inFileName Source file where the exception is thrown.
 *  \param inLineNumber Line in the source file.
 */
TargetedException::TargetedException(std::string  inMessage,
                                     std::string  inFileName,
                                     unsigned int inLineNumber) :
	Exception(inMessage),
	mFileName(inFileName),
	mLineNumber(inLineNumber)
{ }


/*!
 *  \brief Writes the source location, then the message and stack trace (Beagle::Exception::explain()).
 *  \param ioES Stream written to.
 *
 *  The first line is `From file 'FILE', line LINE :` (FILE and LINE stand for the values) (see the class
 *  description).
 */
void TargetedException::explain(std::ostream& ioES) throw()
{
	ioES << "From file '" << mFileName << "', line " << mLineNumber << " :";
	ioES << std::endl
	     << std::flush;
	Exception::explain(ioES);
}
