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
 *  \file   Beagle/Core/IsLessPointerPredicate.hpp
 *  \brief  Definition of the class IsLessPointerPredicate.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IsLessPointerPredicate, the "less than" order on the objects
 *  that two smart pointers point to.
 */

#ifndef Beagle_Core_IsLessPointerPredicate_hpp
#define Beagle_Core_IsLessPointerPredicate_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"

namespace Beagle
{


/*!
 *  \class IsLessPointerPredicate Beagle/Core/IsLessPointerPredicate.hpp "Beagle/Core/IsLessPointerPredicate.hpp"
 *  \brief Binary predicate: orders smart pointers by the objects they point to, smallest first.
 *  \ingroup Core
 *  \ingroup Utils
 *
 *  Applies Beagle::Object::isLess() to the pointed objects. For individuals,
 *  isLess() compares fitnesses, so "less" means "worse": with this predicate,
 *  std::make_heap() and std::pop_heap() put the best individual at the front of
 *  the range. The replacement strategies use it this way to extract the best
 *  individuals of a deme one by one (Beagle::EC::GenerationalOp,
 *  Beagle::EC::SteadyStateOp, Beagle::EC::MuCommaLambdaOp,
 *  Beagle::EC::MuPlusLambdaOp, Beagle::EC::DecimateOp, Beagle::HallOfFame), and
 *  Beagle::Container::isLess() uses it for its lexicographic comparison.
 *
 *  A null pointer is neither less nor greater than anything: the predicate
 *  returns false when either pointer is null. A range that mixes null and set
 *  pointers is therefore not ordered by a strict weak ordering, and must not be
 *  sorted or heaped with it.
 *
 *  \sa Beagle::IsMorePointerPredicate, Beagle::IsEqualPointerPredicate
 */
class IsLessPointerPredicate
{

public:
	//! Default constructor.
	IsLessPointerPredicate()
	{ }
	//! Destructor.
	~IsLessPointerPredicate()
	{ }

	/*!
	 *  \brief Tests whether the left object is less than the right one.
	 *  \param inLeftPtr Pointer to the left object; may be null.
	 *  \param inRightPtr Pointer to the right object; may be null.
	 *  \return False if either pointer is null; otherwise the left object's
	 *    Beagle::Object::isLess() applied to the right object.
	 */
	inline bool operator()(const Pointer& inLeftPtr, const Pointer& inRightPtr) const
	{
		Beagle_StackTraceBeginM();
		if((!inLeftPtr) || (!inRightPtr)) return false;
		return inLeftPtr->isLess(*inRightPtr);
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_IsLessPointerPredicate_hpp
