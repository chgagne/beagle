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
 *  \file    IsEqualMapPairPredicate.hpp
 *  \brief   Definition of class IsEqualMapPairPredicate.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    January 29, 2002
 *
 *  $Id: IsEqualMapPairPredicate.hpp,v 1.2 2002/02/27 19:23:27 cgagne Exp cgagne $
 */

#ifndef Beagle_IsEqualMapPairPredicate_hpp
#define Beagle_IsEqualMapPairPredicate_hpp

#include <utility>
#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"

namespace Beagle {


/*!
 *  \brief Binary predicate functor that test if two std::pair<std::string,Object::Handle> are equals.
 *
 *  The IsEqualMapPairPredicate is compliant with the STL
 *  <A HREF="http://www.sgi.com/tech/stl/BinaryPredicate.html">BinaryPredicate</A> functor.
 */
class IsEqualMapPairPredicate {

public:
  IsEqualMapPairPredicate() { }   //!< \brief Contructor.
  ~IsEqualMapPairPredicate() { }  //!< \brief Destructor.

  /*!
   *  \brief Test if the pairs are equal.
   *  \param inLeftPair Left map pair object to compare.
   *  \param inRightPair Right map pair to compare.
   */
  inline bool operator()(const std::pair<std::string,Object::Handle>& inLeftPair,
                         const std::pair<std::string,Object::Handle>& inRightPair) const
  {
    if(inLeftPair.first != inRightPair.first) return false;
    if( (!inLeftPair.second) && (!inRightPair.second) ) return true;
    else if( (!inLeftPair.second) || (!inRightPair.second) ) return false;
    return inLeftPair.second->isEqual(*inRightPair.second);
  }

};

}

#endif // Beagle_IsEqualMapPairPredicate_hpp
