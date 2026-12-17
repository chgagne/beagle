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
 *  \file   Beagle/Core/IsEqualMapPairPredicate.hpp
 *  \brief  Definition of the class IsEqualMapPairPredicate.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IsEqualMapPairPredicate, the equality test on the entries of
 *  a Beagle::Map.
 */

#ifndef Beagle_Core_IsEqualMapPairPredicate_hpp
#define Beagle_Core_IsEqualMapPairPredicate_hpp

#include <utility>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"

namespace Beagle
{


/*!
 *  \class IsEqualMapPairPredicate Beagle/Core/IsEqualMapPairPredicate.hpp "Beagle/Core/IsEqualMapPairPredicate.hpp"
 *  \brief Binary predicate: two (key, object handle) pairs are equal when their keys and objects are.
 *  \ingroup Core
 *  \ingroup Utils
 *
 *  Compares the entries of a Beagle::Map, which are
 *  `std::pair<std::string, Object::Handle>`. Two entries are equal when their keys
 *  are equal and either both handles are null, or both are set and the objects are
 *  equal by Beagle::Object::isEqual(). An entry with a null handle never equals
 *  one with a set handle. Beagle::Map::isEqual() passes it to std::equal().
 *
 *  \sa Beagle::IsLessMapPairPredicate, Beagle::IsEqualPointerPredicate
 */
class IsEqualMapPairPredicate
{

public:
	//! Default constructor.
	IsEqualMapPairPredicate()
	{ }
	//! Destructor.
	~IsEqualMapPairPredicate()
	{ }

	/*!
	 *  \brief Tests whether two map entries are equal.
	 *  \param inLeftPair Left entry.
	 *  \param inRightPair Right entry.
	 *  \return True if the keys are equal and the objects are both null or equal
	 *    by Beagle::Object::isEqual(), false otherwise.
	 */
	inline bool operator()(const std::pair<std::string, Object::Handle>& inLeftPair,
	                       const std::pair<std::string, Object::Handle>& inRightPair) const
	{
		Beagle_StackTraceBeginM();
		if(inLeftPair.first != inRightPair.first) return false;
		if((!inLeftPair.second) && (!inRightPair.second))
			return true;
		else if((!inLeftPair.second) || (!inRightPair.second))
			return false;
		return inLeftPair.second->isEqual(*inRightPair.second);
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_IsEqualMapPairPredicate_hpp
