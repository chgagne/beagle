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
 *  \file   Beagle/Core/AssertException.cpp
 *  \brief  Implementation of class AssertException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an AssertException.
 *  \param inMessage    Message describing the failed check.
 *  \param inFileName   Source file of the check (\c __FILE__ in the macros).
 *  \param inLineNumber Line of the check (\c __LINE__ in the macros).
 */
AssertException::AssertException(std::string  inMessage,
                                 std::string  inFileName,
                                 unsigned int inLineNumber) :
	TargetedException(inMessage, inFileName, inLineNumber)
{ }


/*!
 *  \brief  Returns the name of the exception class.
 *  \return "Beagle::AssertException".
 */
const char* AssertException::getExceptionName() const throw()
{
	return "Beagle::AssertException";
}
