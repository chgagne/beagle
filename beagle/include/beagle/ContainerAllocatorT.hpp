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
 *  \file    beagle/ContainerAllocatorT.hpp
 *  \brief   Definition of the class template ContainerAllocatorT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 16:47:57 $
 */

#ifndef Beagle_ContainerAllocatorT_hpp
#define Beagle_ContainerAllocatorT_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"


namespace Beagle {

/*!
 *  \brief Templated class defining a T-type container allocator.
 *  \param T The container type allocated.
 *  \param BaseType The base type from which the actual allocator type is derived.
 *  \param ContainerTypeAllocType The container's type allocator type.
 */
template <class T, class BaseType, class ContainerTypeAllocType>
class ContainerAllocatorT : public BaseType {

public:

  // Nested standard Beagle Object types
  //! ContainerAllocatorT allocator type.
  typedef AllocatorT<ContainerAllocatorT<T,BaseType,ContainerTypeAllocType>,typename BaseType::Alloc>
          Alloc;
  //! ContainerAllocatorT handle type.
  typedef PointerT<ContainerAllocatorT<T,BaseType,ContainerTypeAllocType>,typename BaseType::Handle>
          Handle;
  //! ContainerAllocatorT bag type.
  typedef ContainerT<ContainerAllocatorT<T,BaseType,ContainerTypeAllocType>,typename BaseType::Bag>
          Bag;

  explicit ContainerAllocatorT(typename ContainerTypeAllocType::Handle inContainerTypeAlloc=NULL);
  virtual ~ContainerAllocatorT() { }

  virtual Object* allocate() const;
  virtual Object* clone(const Object& inOrigObj) const;
  virtual void    copy(Object& outCopyObj, const Object& inOrigObj) const;

  /*!
   *  \brief Get the container type allocator.
   *  \return Constant handle to the container type allocator.
   */
  inline const typename ContainerTypeAllocType::Handle getContainerTypeAlloc() const
  {
    return castHandleT<const ContainerTypeAllocType>(mContainerTypeAlloc);
  }

  /*!
   *  \brief Get the container type allocator.
   *  \return Handle to the container type allocator.
   */
  inline typename ContainerTypeAllocType::Handle getContainerTypeAlloc()
  {
    return castHandleT<ContainerTypeAllocType>(mContainerTypeAlloc);
  }

  /*!
   *  \brief Set the container type allocator.
   *  \param inContainerTypeAlloc The new container type allocator.
   */
  inline void setContainerTypeAlloc(typename ContainerTypeAllocType::Handle inContainerTypeAlloc)
  {
    mContainerTypeAlloc = inContainerTypeAlloc;
  }

};

}


/*!
 *  \brief Constructor of a T-type container allocator.
 *  \param inContainerTypeAlloc Type allocator given to the container allocated.
 */
template <class T, class BaseType, class ContainerTypeAllocType>
Beagle::ContainerAllocatorT<T,BaseType,ContainerTypeAllocType>::ContainerAllocatorT(
  typename ContainerTypeAllocType::Handle inContainerTypeAlloc) :
  BaseType(inContainerTypeAlloc)
{ }


/*!
 *  \brief  Allocate a plain new container on the heap by giving it the type allocator.
 *  \return Pointer to the allocated container.
 *  \throw  InternalException When the program goes out of memory.
 */
template <class T, class BaseType, class ContainerTypeAllocType>
Beagle::Object* Beagle::ContainerAllocatorT<T,BaseType,ContainerTypeAllocType>::allocate() const
{
#if Beagle_NoDebug == 0
  T* lT = new T(castHandleT<ContainerTypeAllocType>(mContainerTypeAlloc));
  if(!lT) throw Beagle_InternalExceptionM("Out of memory");
  return lT;
#else // Beagle_NoDebug == 0
  return new T(castHandleT<ContainerTypeAllocType>(mContainerTypeAlloc));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief  Allocate a new container on the heap that is a clone an existing object.
 *  \param  inOrigObj Constant reference to the original container object to clone.
 *  \return Pointer to the allocated container.
 *  \throw  InternalException When the program goes out of memory.
 */
template <class T, class BaseType, class ContainerTypeAllocType>
Beagle::Object* Beagle::ContainerAllocatorT<T,BaseType,ContainerTypeAllocType>::clone(
  const Beagle::Object& inOrigObj) const
{
#if Beagle_NoDebug == 0
  T* lT = new T(castObjectT<const T&>(inOrigObj));
  if(!lT) throw Beagle_InternalExceptionM("Out of memory");
  return lT;
#else // Beagle_NoDebug == 0
  return new T(castObjectT<const T&>(inOrigObj));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief Copy a container into another.
 *  \param outCopyObj Constant reference to the original container to copy.
 *  \param inOrigObj  Reference to the container that is a copy of the original.
 */
template <class T, class BaseType, class ContainerTypeAllocType>
void Beagle::ContainerAllocatorT<T,BaseType,ContainerTypeAllocType>::copy(
  Beagle::Object& outCopyObj, const Beagle::Object& inOrigObj) const
{
  T& lCopyT = castObjectT<T&>(outCopyObj);
  const T& lOrigT = castObjectT<const T&>(inOrigObj);
  lCopyT = lOrigT;
}


#endif // Beagle_ContainerAllocatorT_hpp

