/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */

/*!
 *  \file    beagle/IsLessPointerPredicate.hpp
 *  \brief   Definition of class IsLessPointerPredicate.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:48:00 $
 */

#ifndef Beagle_IsLessPointerPredicate_hpp
#define Beagle_IsLessPointerPredicate_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"

namespace Beagle {


/*!
 *  \brief Binary predicate functor that test the ordering of two pointed Objects.
 *
 *  The IsLessPointerPredicate is compliant with the STL
 *  <A HREF="http://www.sgi.com/tech/stl/StrictWeakOrdering.html">Strict Weak Ordering</A> functor.
 */
class IsLessPointerPredicate {

public:
  IsLessPointerPredicate() { }
  ~IsLessPointerPredicate() { }

  /*!
   *  \brief Test the ordering of two pointed Objects.
   *  \param inLeftPtr Pointer to the left object to compare.
   *  \param inRightPtr Pointer to the right object to compare.
   */
  inline bool operator()(const Pointer& inLeftPtr, const Pointer& inRightPtr) const
  {
    if( (!inLeftPtr) || (!inRightPtr) ) return false;
    return inLeftPtr->isLess(*inRightPtr);
  }

};

}

#endif // Beagle_IsLessPointerPredicate_hpp
