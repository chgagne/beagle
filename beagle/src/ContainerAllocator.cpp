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
 *  \file    beagle/src/ContainerAllocator.cpp
 *  \brief   Source code of class ContainerAllocator.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 21:09:19 $
 */

#include "beagle/ContainerAllocator.hpp"
#include "beagle/Container.hpp"

using namespace Beagle;


/*!
 *  \brief Constructor of container allocator.
 *  \param inContainerTypeAlloc Type allocator given to the container allocated.
 */
ContainerAllocator::ContainerAllocator(Object::Alloc::Handle inContainerTypeAlloc) :
  mContainerTypeAlloc(inContainerTypeAlloc)
{ }


/*!
 *  \brief  Allocate a plain new container on the heap by giving it the type allocator.
 *  \return Pointer to the allocated container.
 *  \throw InternalException When the program goes out of memory.
 */
Object* ContainerAllocator::allocate() const
{
#if Beagle_NoDebug == 0
  Container* lContainer = new Container(mContainerTypeAlloc);
  if(!lContainer) throw Beagle_InternalExceptionM("Out of memory");
  return lContainer;
#else // Beagle_NoDebug == 0
  return new Container(mContainerTypeAlloc);
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief  Allocate a new container on the heap that is a clone an existing object.
 *  \param  inOrigObj Constant reference to the original container object to clone.
 *  \return Pointer to the allocated container.
 *  \throw  InternalException When the program goes out of memory.
 */
Object* ContainerAllocator::clone(const Object& inOrigObj) const
{
#if Beagle_NoDebug == 0
  Container* lContainer = new Container(castObjectT<const Container&>(inOrigObj));
  if(!lContainer) throw Beagle_InternalExceptionM("Out of memory");
  return lContainer;
#else // Beagle_NoDebug == 0
  return new Container(castObjectT<const Container&>(inOrigObj));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief Copy a container into another.
 *  \param outCopyObj Constant reference to the original container to copy.
 *  \param inOrigObj Reference to the container that is a copy of the original.
 */
void ContainerAllocator::copy(Object& outCopyObj, const Object& inOrigObj) const
{
  Container& lCopyT = castObjectT<Container&>(outCopyObj);
  const Container& lOrigT = castObjectT<const Container&>(inOrigObj);
  lCopyT = lOrigT;
}

