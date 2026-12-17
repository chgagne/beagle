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
 *  \file   Beagle/Core/IsEqualPointerPredicate.hpp
 *  \brief  Definition of the class IsEqualPointerPredicate.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IsEqualPointerPredicate, the equality test on the objects
 *  that two smart pointers point to.
 */

#ifndef Beagle_Core_IsEqualPointerPredicate_hpp
#define Beagle_Core_IsEqualPointerPredicate_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"

namespace Beagle
{


/*!
 *  \class IsEqualPointerPredicate Beagle/Core/IsEqualPointerPredicate.hpp "Beagle/Core/IsEqualPointerPredicate.hpp"
 *  \brief Binary predicate: two smart pointers are equal when the objects they point to are.
 *  \ingroup Core
 *  \ingroup Utils
 *
 *  Compares the pointed objects, not the addresses: two Beagle::Pointer are
 *  equal when both are null, or when both are set and the objects are equal by
 *  Beagle::Object::isEqual(). A null pointer never equals a set one.
 *  Beagle::Container::isEqual() passes it to std::equal() to compare two
 *  containers element by element.
 *
 *  \sa Beagle::IsLessPointerPredicate, Beagle::IsEqualMapPairPredicate
 */
class IsEqualPointerPredicate
{

public:
	//! Default constructor.
	IsEqualPointerPredicate()
	{ }
	//! Destructor.
	~IsEqualPointerPredicate()
	{ }

	/*!
	 *  \brief Tests whether the objects pointed to are equal.
	 *  \param inLeftPtr Pointer to the left object; may be null.
	 *  \param inRightPtr Pointer to the right object; may be null.
	 *  \return True if both pointers are null, or both are set and the left object
	 *    is equal to the right one by Beagle::Object::isEqual(); false otherwise.
	 */
	inline bool operator()(const Pointer& inLeftPtr, const Pointer& inRightPtr) const
	{
		Beagle_StackTraceBeginM();
		if((!inLeftPtr) && (!inRightPtr))
			return true;
		else if((!inLeftPtr) || (!inRightPtr))
			return false;
		return inLeftPtr->isEqual(*inRightPtr);
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_IsEqualPointerPredicate_hpp
