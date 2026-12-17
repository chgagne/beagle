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
 *  \file   Beagle/Core/IsLessMapPairPredicate.hpp
 *  \brief  Definition of the class IsLessMapPairPredicate.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IsLessMapPairPredicate, the ordering of the entries of a
 *  Beagle::Map.
 */

#ifndef Beagle_Core_IsLessMapPairPredicate_hpp
#define Beagle_Core_IsLessMapPairPredicate_hpp

#include <string>
#include <utility>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"

namespace Beagle
{


/*!
 *  \class IsLessMapPairPredicate Beagle/Core/IsLessMapPairPredicate.hpp "Beagle/Core/IsLessMapPairPredicate.hpp"
 *  \brief Binary predicate: lexicographic order of (key, object handle) pairs.
 *  \ingroup Core
 *  \ingroup Utils
 *
 *  Orders the entries of a Beagle::Map, which are
 *  `std::pair<std::string, Object::Handle>`, first by key (std::string order),
 *  then, for equal keys, by object: a null handle comes before any set handle, two
 *  null handles are equivalent, and two set handles are ordered by
 *  Beagle::Object::isLess(). It is a strict weak ordering as long as isLess() is
 *  one on the objects. Beagle::Map::isLess() passes it to
 *  std::lexicographical_compare().
 *
 *  \sa Beagle::IsEqualMapPairPredicate, Beagle::IsLessPointerPredicate
 */
class IsLessMapPairPredicate
{

public:
	//! Default constructor.
	IsLessMapPairPredicate()
	{ }
	//! Destructor.
	~IsLessMapPairPredicate()
	{ }

	/*!
	 *  \brief Tests whether a map entry comes before another.
	 *  \param inLeftPair Left entry.
	 *  \param inRightPair Right entry.
	 *  \return True if the left key is less than the right key, or if the keys are
	 *    equal and the left object comes first (null before set, then
	 *    Beagle::Object::isLess()); false otherwise.
	 */
	inline bool operator()(const std::pair<std::string, Object::Handle>& inLeftPair,
	                       const std::pair<std::string, Object::Handle>& inRightPair) const
	{
		Beagle_StackTraceBeginM();
		// Lexicographic order: by key, then by value, a null value first.
		if(inLeftPair.first < inRightPair.first) return true;
		if(inRightPair.first < inLeftPair.first) return false;
		if(!inRightPair.second) return false;
		if(!inLeftPair.second) return true;
		return inLeftPair.second->isLess(*inRightPair.second);
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_IsLessMapPairPredicate_hpp
