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
 *  \file    UnifBagAllocT.hpp
 *  \brief   Definition of class template UnifBagAllocT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 22, 2001
 *
 *  $Id: UnifBagAllocT.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_UnifBagAllocT_hpp
#define Beagle_UnifBagAllocT_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Bag.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UnifBagAlloc.hpp"


namespace Beagle {

/*!
 *  \brief Templated class defining a T-type uniform bag allocator.
 *  \param T The uniform bag type allocated.
 *  \param BaseType The base type from which the actual allocator type is derived.
 *  \param ContainedAllocType Contained type allocator used to fill the uniform bags.
 */
template <class T, class BaseType, class ContainedAllocType>
class UnifBagAllocT : public BaseType {

public:

  // Nested standard Beagle Object types
  //! UnifBagAllocT allocator type.
  typedef AllocatorT<UnifBagAllocT<T,BaseType,ContainedAllocType>,typename BaseType::Alloc>
          Alloc;
  //! UnifBagAllocT handle type.
  typedef PointerT<UnifBagAllocT<T,BaseType,ContainedAllocType>,typename BaseType::Handle>
          Handle;
  //! UnifBagAllocT mixed bag type.
  typedef BagT<UnifBagAllocT<T,BaseType,ContainedAllocType>,typename BaseType::MixedBag>
          MixedBag;
  //! UnifBagAllocT uniform bag type.
  typedef UniformBagT<UnifBagAllocT<T,BaseType,ContainedAllocType>,typename BaseType::UnifBag>
          UnifBag;

           UnifBagAllocT();
  explicit UnifBagAllocT(typename ContainedAllocType::Handle inUnifBagTypeAlloc);
  virtual ~UnifBagAllocT() { }  //!< \brief Destructor.

  virtual Object* allocate() const;
  virtual Object* clone(const Object& inOrigObj) const;
  virtual void    copy(Object& outCopyObj, const Object& inOrigObj) const;

  /*!
   *  \brief Get the uniform bag contained type allocator.
   *  \return Constant handle to the uniform bag contained type allocator.
   */
  inline const typename ContainedAllocType::Handle getUnifBagTypeAlloc() const
  {
    return object_cast<const ContainedAllocType>(mUnifBagTypeAlloc);
  }

  /*!
   *  \brief Get the uniform bag contained type allocator.
   *  \return Handle to the uniform bag contained type allocator.
   */
  inline typename ContainedAllocType::Handle getUnifBagTypeAlloc()
  {
    return object_cast<ContainedAllocType>(mUnifBagTypeAlloc);
  }

  /*!
   *  \brief Set the uniform bag contained type allocator.
   *  \param inUnifBagTypeAlloc The new uniform bag contained type allocator.
   */
  inline void setUnifBagTypeAlloc(typename ContainedAllocType::Handle inUnifBagTypeAlloc)
  {
    mUnifBagTypeAlloc = inUnifBagTypeAlloc;
  }

};

}


/*!
 *  \brief Constructor of a T-type uniform bag allocator.
 */
template <class T, class BaseType, class ContainedAllocType>
Beagle::UnifBagAllocT<T,BaseType,ContainedAllocType>::UnifBagAllocT() :
  BaseType(typename ContainedAllocType::Handle(new ContainedAllocType))
{ }


/*!
 *  \brief Constructor of a T-type uniform bag allocator.
 *  \param inUnifBagTypeAlloc Type allocator given to the uniform bag allocated.
 */
template <class T, class BaseType, class ContainedAllocType>
Beagle::UnifBagAllocT<T,BaseType,ContainedAllocType>::UnifBagAllocT(
  typename ContainedAllocType::Handle inUnifBagTypeAlloc) :
  BaseType(inUnifBagTypeAlloc)
{ }


/*!
 *  \brief  Allocate a plain new uniform bag and the heap by giving it the type allocator.
 *  \return Pointer to the allocated uniform bag.
 */
template <class T, class BaseType, class ContainedAllocType>
Beagle::Object* Beagle::UnifBagAllocT<T,BaseType,ContainedAllocType>::allocate() const
{
#if Beagle_NoDebug == 0
  T* lUniformBag = new T(object_cast<ContainedAllocType>(mUnifBagTypeAlloc));
  if(!lUniformBag) throw Beagle_InternalExceptionM("Out of memory");
  return lUniformBag;
#else // Beagle_NoDebug == 0
  return new T(object_cast<ContainedAllocType>(mUnifBagTypeAlloc));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief  Allocate a new uniform bag on the heap that is a clone an existing object.
 *  \param  inOrigObj Constant reference to the original uniform bag object to clone.
 *  \return Pointer to the allocated uniform bag.
 */
template <class T, class BaseType, class ContainedAllocType>
Beagle::Object* Beagle::UnifBagAllocT<T,BaseType,ContainedAllocType>::clone(
  const Beagle::Object& inOrigObj) const
{
#if Beagle_NoDebug == 0
  T* lUniformBag = new T(object_cast<const T&>(inOrigObj));
  if(!lUniformBag) throw Beagle_InternalExceptionM("Out of memory");
  return lUniformBag;
#else // Beagle_NoDebug == 0
  return new T(object_cast<const T&>(inOrigObj));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief Copy a uniform bag into another.
 *  \param outCopyObj Constant reference to the original uniform bag to copy.
 *  \param inOrigObj  Reference to the uniform bag that is a copy of the original.
 */
template <class T, class BaseType, class ContainedAllocType>
void Beagle::UnifBagAllocT<T,BaseType,ContainedAllocType>::copy(
  Beagle::Object& outCopyObj, const Beagle::Object& inOrigObj) const
{
  T& lCopyT = object_cast<T&>(outCopyObj);
  const T& lOrigT = object_cast<const T&>(inOrigObj);
  lCopyT = lOrigT;
}


#endif // Beagle_UnifBagAllocT_hpp

