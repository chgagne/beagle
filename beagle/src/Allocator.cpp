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
 *  \file    beagle/src/Allocator.cpp
 *  \brief   Source code of class Allocator.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 21:09:19 $
 */

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/InternalException.hpp"

using namespace Beagle;


/*!
 *  \brief  Allocate a new Object and the heap.
 *  \return Pointer to the allocated Object.
 */
Beagle::Object* Beagle::Allocator::allocate() const
{
#if Beagle_NoDebug == 0
  Object* lObject = new Object;
  if(!lObject) throw Beagle_InternalExceptionM("Out of memory");
  return lObject;
#else // Beagle_NoDebug == 0
  return new Object;
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief  Allocate a new Object on the heap that is a clone an existing object.
 *  \param  inOrigObj Constant reference to the original Object to clone.
 *  \return Pointer to the allocated Object.
 */
Beagle::Object* Beagle::Allocator::clone(const Beagle::Object& inOrigObj) const
{
#if Beagle_NoDebug == 0
  Object* lObject = new Object(inOrigObj);
  if(!lObject) throw Beagle_InternalExceptionM("Out of memory");
  return lObject;
#else // Beagle_NoDebug == 0
  return new Object(inOrigObj);
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief Copy an Object on another.
 *  \param outCopyObj Constant reference to the original object to copy.
 *  \param inOrigObj  Reference to the object that is a copy of the original.
 */
void Beagle::Allocator::copy(Beagle::Object& outCopyObj,
                             const Beagle::Object& inOrigObj) const
{
  outCopyObj = inOrigObj;
}

