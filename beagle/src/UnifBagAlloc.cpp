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
 *  \file    UnifBagAlloc.cpp
 *  \brief   Source code of class UnifBagAlloc.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 22, 2001
 *
 *  $Id: UnifBagAlloc.cpp,v 1.4 2002/03/11 15:19:57 cgagne Exp cgagne $
 */

#include "beagle/UnifBagAlloc.hpp"
#include "beagle/UniformBag.hpp"

using namespace Beagle;


/*!
 *  \brief Constructor of uniform bag allocator.
 */
UnifBagAlloc::UnifBagAlloc() :
  mUnifBagTypeAlloc(new Object::Alloc)
{ }


/*!
 *  \brief Constructor of uniform bag allocator.
 *  \param inUnifBagTypeAlloc Type allocator given to the uniform bag allocated.
 */
UnifBagAlloc::UnifBagAlloc(Object::Alloc::Handle inUnifBagTypeAlloc) :
  mUnifBagTypeAlloc(inUnifBagTypeAlloc)
{ }


/*!
 *  \brief  Allocate a plain new uniform bag and the heap by giving it the type allocator.
 *  \return Pointer to the allocated uniform bag.
 */
Object* UnifBagAlloc::allocate() const
{
#if Beagle_NoDebug == 0
  UniformBag* lUniformBag = new UniformBag(mUnifBagTypeAlloc);
  if(!lUniformBag) throw Beagle_InternalExceptionM("Out of memory");
  return lUniformBag;
#else // Beagle_NoDebug == 0
  return new UniformBag(mUnifBagTypeAlloc);
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief  Allocate a new uniform bag on the heap that is a clone an existing object.
 *  \param  inOrigObj Constant reference to the original uniform bag object to clone.
 *  \return Pointer to the allocated uniform bag.
 */
Object* UnifBagAlloc::clone(const Object& inOrigObj) const
{
#if Beagle_NoDebug == 0
  UniformBag* lUniformBag = new UniformBag(object_cast<const UniformBag&>(inOrigObj));
  if(!lUniformBag) throw Beagle_InternalExceptionM("Out of memory");
  return lUniformBag;
#else // Beagle_NoDebug == 0
  return new UniformBag(object_cast<const UniformBag&>(inOrigObj));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief Copy a uniform bag into another.
 *  \param outCopyObj Constant reference to the original uniform bag to copy.
 *  \param inOrigObj  Reference to the uniform bag that is a copy of the original.
 */
void UnifBagAlloc::copy(Object& outCopyObj, const Object& inOrigObj) const
{
  UniformBag& lCopyT = object_cast<UniformBag&>(outCopyObj);
  const UniformBag& lOrigT = object_cast<const UniformBag&>(inOrigObj);
  lCopyT = lOrigT;
}

