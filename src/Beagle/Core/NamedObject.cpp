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
 *  \file   Beagle/Core/NamedObject.cpp
 *  \brief  Source code of the class NamedObject.
 *  \author Matthew Walker
 *  \author Christian Gagne
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a named object.
 *  \param inName Name of the object; "Unnamed Object" by default.
 */
NamedObject::NamedObject(const std::string& inName) :
	mName(inName)
{ }


/*!
 *  \brief Returns the name of the object.
 *  \return The name given at construction or by the last call to setName().
 */
const std::string& NamedObject::getName() const
{
	Beagle_StackTraceBeginM();
	return mName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Changes the name of the object.
 *  \param inName New name.
 *
 *  For a component or an operator already inserted in a map under its name, the
 *  map key is not changed.
 */
void NamedObject::setName(const std::string& inName)
{
	Beagle_StackTraceBeginM();
	mName = inName;
	Beagle_StackTraceEndM();
}
