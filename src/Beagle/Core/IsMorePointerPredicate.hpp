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
 *  \file   Beagle/Core/IsMorePointerPredicate.hpp
 *  \brief  Definition of the class IsMorePointerPredicate.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IsMorePointerPredicate, the "greater than" order on the
 *  objects that two smart pointers point to.
 */

#ifndef Beagle_Core_IsMorePointerPredicate_hpp
#define Beagle_Core_IsMorePointerPredicate_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"

namespace Beagle
{


/*!
 *  \class IsMorePointerPredicate Beagle/Core/IsMorePointerPredicate.hpp "Beagle/Core/IsMorePointerPredicate.hpp"
 *  \brief Binary predicate: orders smart pointers by the objects they point to, largest first.
 *  \ingroup Core
 *  \ingroup Utils
 *
 *  The reverse of Beagle::IsLessPointerPredicate: the left object is "more" than
 *  the right one when the right one's Beagle::Object::isLess() says it is less.
 *  For individuals, this sorts the best first: std::sort() or std::stable_sort()
 *  with it gives a deme in decreasing order of fitness, as
 *  Beagle::CMA::MuWCommaLambdaCMAFltVecOp, Beagle::ES::RecombinationWeightedOp and
 *  Beagle::SAES::RecombinationWeightedOp do before weighting the best parents, and
 *  std::make_heap() with it puts the worst individual at the front
 *  (Beagle::EC::HierarchicalFairCompetitionOp).
 *
 *  As with IsLessPointerPredicate, the predicate returns false when either pointer
 *  is null, so a range that mixes null and set pointers is not strictly weakly
 *  ordered by it.
 *
 *  \sa Beagle::IsLessPointerPredicate
 */
class IsMorePointerPredicate
{

public:
	//! Default constructor.
	IsMorePointerPredicate()
	{ }
	//! Destructor.
	~IsMorePointerPredicate()
	{ }

	/*!
	 *  \brief Tests whether the left object is greater than the right one.
	 *  \param inLeftPtr Pointer to the left object; may be null.
	 *  \param inRightPtr Pointer to the right object; may be null.
	 *  \return False if either pointer is null; otherwise the right object's
	 *    Beagle::Object::isLess() applied to the left object.
	 */
	inline bool operator()(const Pointer& inLeftPtr, const Pointer& inRightPtr) const
	{
		Beagle_StackTraceBeginM();
		if((!inLeftPtr) || (!inRightPtr)) return false;
		return inRightPtr->isLess(*inLeftPtr);
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_IsMorePointerPredicate_hpp
