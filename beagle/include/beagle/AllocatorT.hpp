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
 *  \file    AllocatorT.hpp
 *  \brief   Definition of class template AllocatorT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 21, 2001
 *
 *  $Id: AllocatorT.hpp,v 1.8 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_AllocatorT_hpp
#define Beagle_AllocatorT_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/object_cast.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/InternalException.hpp"


namespace Beagle {

// Forward declarations.
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;

/*!
 *  \brief Templated class defining a T-type allocator.
 *  \param T Type of object allocated.
 *  \param BaseType Base type from which the actual allocator type is derived.
 */
template <class T, class BaseType>
class AllocatorT : public BaseType {

public:

  // Nested standard Beagle Object types
  //! AllocatorT allocator type.
  typedef AllocatorT<AllocatorT<T,BaseType>,typename BaseType::Alloc>
          Alloc;
  //! AllocatorT handle type.
  typedef PointerT<AllocatorT<T,BaseType>,typename BaseType::Handle>
          Handle;
  //! AllocatorT mixed bag type.
  typedef BagT<AllocatorT<T,BaseType>,typename BaseType::MixedBag>
          MixedBag;
  //! AllocatorT uniform bag type.
  typedef UniformBagT<AllocatorT<T,BaseType>,typename BaseType::UnifBag>
          UnifBag;

           AllocatorT() { }  //!< \brief Constructor.
  virtual ~AllocatorT() { }  //!< \brief Destructor.

  virtual Object* allocate() const;
  virtual Object* clone(const Object& inOrigObj) const;
  virtual void    copy(Object& outCopyObj, const Object& inOrigObj) const;

};

}


/*!
 *  \brief  Allocate a new T-type object and the heap.
 *  \return Pointer to the allocated T-type object.
 */
template <class T, class BaseType>
Beagle::Object* Beagle::AllocatorT<T,BaseType>::allocate() const
{
#if Beagle_NoDebug == 0
  T* lT = new T;
  if(!lT) throw Beagle_InternalExceptionM("Out of memory");
  return lT;
#else //  Beagle_NoDebug == 0
  return new T;
#endif //  Beagle_NoDebug == 0
}


/*!
 *  \brief  Allocate a new T-type object on the heap that is a clone an existing object.
 *  \param  inOrigObj Constant reference to the original T-type object to clone.
 *  \return Pointer to the allocated T-type object.
 */
template <class T, class BaseType>
Beagle::Object* Beagle::AllocatorT<T,BaseType>::clone(const Beagle::Object& inOrigObj) const
{
#if Beagle_NoDebug == 0
  T* lT = new T(object_cast<const T&>(inOrigObj));
  if(!lT) throw Beagle_InternalExceptionM("Out of memory");
  return lT;
#else // Beagle_NoDebug == 0
  return new T(object_cast<const T&>(inOrigObj));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief Copy a T-type object into another.
 *  \param outCopyObj Constant reference to the original object to copy.
 *  \param inOrigObj  Reference to the object that is a copy of the original.
 */
template <class T, class BaseType>
void Beagle::AllocatorT<T,BaseType>::copy(Beagle::Object& outCopyObj,
                                          const Beagle::Object& inOrigObj) const
{
  T& lCopyT = object_cast<T&>(outCopyObj);
  const T& lOrigT = object_cast<const T&>(inOrigObj);
  lCopyT = lOrigT;
}


#endif // Beagle_AllocatorT_hpp

