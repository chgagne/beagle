/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    IsEqualPointerPredicate.hpp
 *  \brief   Definition of class IsEqualPointerPredicate.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 20, 2001
 *
 *  $Id: IsEqualPointerPredicate.hpp,v 1.3 2002/02/27 19:23:27 cgagne Exp cgagne $
 */

#ifndef Beagle_IsEqualPointerPredicate_hpp
#define Beagle_IsEqualPointerPredicate_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"

namespace Beagle {


/*!
 *  \brief Binary predicate functor that test if two pointed Objects are equals.
 *
 *  The IsEqualPointerPredicate is compliant with the STL
 *  <A HREF="http://www.sgi.com/tech/stl/BinaryPredicate.html">BinaryPredicate</A> functor.
 */
class IsEqualPointerPredicate {

public:
  IsEqualPointerPredicate() { }   //!< \brief Contructor.
  ~IsEqualPointerPredicate() { }  //!< \brief Destructor.

  /*!
   *  \brief Test if the Objects pointed are equal.
   *  \param inLeftPtr Pointer to the left object to compare.
   *  \param inRightPtr Pointer to the right object to compare.
   */
  inline bool operator()(const Pointer& inLeftPtr, const Pointer& inRightPtr) const
  {
    if( (!inLeftPtr) && (!inRightPtr) ) return true;
    else if( (!inLeftPtr) || (!inRightPtr) ) return false;
    return inLeftPtr->isEqual(*inRightPtr);
  }

};

}

#endif // Beagle_IsEqualPointerPredicate_hpp
