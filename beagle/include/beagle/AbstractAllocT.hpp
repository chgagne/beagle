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
 *  \file    AbstractAllocT.hpp
 *  \brief   Definition of abstract templated class AbstractAllocT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 26, 2001
 *
 *  $Id: AbstractAllocT.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_AbstractAllocT_hpp
#define Beagle_AbstractAllocT_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/AllocatorT.hpp"


namespace Beagle {

/*!
 *  This class is usually used to defined the Alloc type of an abstract Beagle class.
 *
 *  \brief Abstract templated allocator class.
 *  \param T Type (abtsract) of object allocated.
 *  \param BaseType Base type from which the actual allocator type is derived.
 */
template <class T, class BaseType>
class AbstractAllocT : public BaseType {

public:

  // Nested standard Beagle Object types

  //! AbstractAllocT allocator type.
  typedef AllocatorT<AbstractAllocT<T,BaseType>,typename BaseType::Alloc>
          Alloc;
  //! AbstractAllocT handle type.
  typedef PointerT<AbstractAllocT<T,BaseType>,typename BaseType::Handle>
          Handle;
  //! AbstractAllocT mixed bag type.
  typedef BagT<AbstractAllocT<T,BaseType>,typename BaseType::MixedBag>
          MixedBag;
  //! AbstractAllocT uniform bag type.
  typedef UniformBagT<AbstractAllocT<T,BaseType>,typename BaseType::UnifBag>
          UnifBag;

           AbstractAllocT() { }  //!< \brief Constructor.
  virtual ~AbstractAllocT() { }  //!< \brief Destructor.

  /*!
   *  \brief  Allocate a brand new object and the heap.
   *  \return Pointer to the allocated object.
   */
  virtual Object* allocate() const =0;

  /*!
   *  \brief  Allocate a new object on the heap that is a clone an existing object.
   *  \param  inOrigObj Constant reference to the original object to clone.
   *  \return Pointer to the allocated object.
   */
  virtual Object* clone(const Object& inOrigObj) const =0;

  /*!
   *  \brief  Copy an object into another.
   *  \param  inOrigObj Constant reference to the original object to copy.
   *  \param  outCopyObj Reference to the object that is a copy of the original.
   */
  virtual void copy(Object& outCopyObj, const Object& inOrigObj) const =0;

};

}

#endif // Beagle_AbstractAllocT_hpp

