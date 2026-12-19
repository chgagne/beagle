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
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/Core/ConcurrentSystemsHint.cpp
 *  \brief  Source code of class ConcurrentSystemsHint.
 */

#include "Beagle/Core.hpp"

#include <algorithm>


/*!
 *  \brief Returns the number of concurrent Systems given by the components of a System.
 *  \param inSystem System whose components are searched.
 *  \return The largest count returned by the components of \p inSystem that
 *    derive from Beagle::ConcurrentSystemsHint; 0 if there is none, or if
 *    every one of them returns 0 (unknown).
 *
 *  The largest count is taken, so that the order of the components does not
 *  matter when a System holds several hints.
 */
unsigned int Beagle::ConcurrentSystemsHint::findConcurrentSystems(const Beagle::System& inSystem)
{
	Beagle_StackTraceBeginM();
	unsigned int lCount = 0;
	for(Beagle::System::const_iterator lItr = inSystem.begin(); lItr != inSystem.end(); ++lItr) {
		const Beagle::ConcurrentSystemsHint* lHint = dynamic_cast<const Beagle::ConcurrentSystemsHint*>(lItr->second.getPointer());
		if(lHint != NULL) lCount = std::max(lCount, lHint->getConcurrentSystems());
	}
	return lCount;
	Beagle_StackTraceEndM();
}
