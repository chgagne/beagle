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
 *  \file    beagle/ContainerT.hpp
 *  \brief   Definition of template ContainerT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:47:57 $
 */

#ifndef Beagle_ContainerT_hpp
#define Beagle_ContainerT_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerAllocator.hpp"
#include "beagle/ContainerAllocatorT.hpp"


namespace Beagle {

template <class T, class BaseType, class ContainerTypeAllocType> class ContainerAllocatorT;

/*!
 *  A container have a type allocator handle used to allocate the object contained.
 *  If the type allocator is NULL, the container is an heterogeneous vector of objects.
 *  If the type allocator refer to an allocator instance, the container is said to be typed.
 *  When the container is type, it contains one type of objects, and the resizing of the container
 *  allocate new objects. But note that the uniformity of the container is not insured if mutating
 *  methods of the inheriting std::vector are used on the container (such push_back and insert) in
 *  such way that the content of the container is modified. The user should always use the method
 *  resize to modify the size (to enlarge or shrink it) of a typed container. The user should also
 *  never insert of modify handles of the typed container unless he really knows what he's doing.
 *
 *  \brief Templated class defining a T-type uniform bag, inheriting from BaseType uniform bag.
 *  \param T Type of the values contained.
 *  \param BaseType Base type from which the actual uniform bag type is derived.
 */
template <class T, class BaseType>
class ContainerT : public BaseType {

public:

  // Nested standard Beagle Object types
  //! ContainerT allocator type.
  typedef ContainerAllocatorT<ContainerT<T,BaseType>,typename BaseType::Alloc,typename T::Alloc>
          Alloc;
  //! ContainerT handle type.
  typedef PointerT<ContainerT<T,BaseType>,typename BaseType::Handle>
          Handle;
  //! ContainerT bag type.
  typedef ContainerT<ContainerT<T,BaseType>,typename BaseType::Bag>
          Bag;

  explicit ContainerT(typename T::Alloc::Handle inTypeAlloc=NULL, unsigned int inN=0);
  explicit ContainerT(typename T::Alloc::Handle inTypeAlloc, unsigned int inN, const T& inModel);
  virtual ~ContainerT() { }

  /*!
   *  \brief Access to a constant handle to the Nth element of the ContainerT.
   *  \param inN Indice of the constant handle (T::Handle) to get.
   *  \return Constant handle (T::Handle) at the indice N.
   */
  inline const typename T::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<T>( std::vector<Pointer>::operator[](inN) );
  }

  /*!
   *  \brief Acces to an handle the Nth element of the ContainerT.
   *  \param inN Indice of the handle (T::Handle) to get.
   *  \return Pointer (T::Handle) at the indice N.
   */
  inline typename T::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<T>( std::vector<Pointer>::operator[](inN) );
  }

  /*!
   *  \brief Get the allocator of the instance contained in to container.
   *  \return An handle to the type allocator.
   */
  inline const typename T::Alloc::Handle getTypeAlloc() const
  {
    return castHandleT<typename T::Alloc>(Container::getTypeAlloc());
  }

  /*!
   *  \brief Get the allocator of the instance contained in to container.
   *  \return An handle to the type allocator.
   */
  inline typename T::Alloc::Handle getTypeAlloc()
  {
    return castHandleT<typename T::Alloc>(Container::getTypeAlloc());
  }

  /*!
   *  \brief Resize the container by allocating object if necessary
   *  \param inN New size of the container.
   */
  inline void resize(unsigned int inN)
  {
    Container::resize(inN);
  }

  /*!
   *  \brief Resize the container by allocating object if necessary
   *  \param inN New size of the container.
   *  \param inModel Model of object to use to allocate the new value of the container.
   */
  inline void resize(unsigned int inN, const T& inModel)
  {
    Container::resize(inN,inModel);
  }

};

}


/*!
 *  \brief Construct a container of the size given.
 *  \param inTypeAlloc Allocator use to fill the container.
 *  \param inN Initial size of the container.
 */
template <class T, class BaseType>
Beagle::ContainerT<T,BaseType>::ContainerT(typename T::Alloc::Handle inTypeAlloc,
                                           unsigned int inN) :
  BaseType(inTypeAlloc, inN)
{ }


/*!
 *  \brief Construct a container of the size given.
 *  \param inTypeAlloc Allocator use to fill the container.
 *  \param inN Initial size of the container.
 *  \param inModel Model of object to use to allocate the new value of the container.
 */
template <class T, class BaseType>
Beagle::ContainerT<T,BaseType>::ContainerT(typename T::Alloc::Handle inTypeAlloc,
                                           unsigned int inN, const T& inModel) :
  BaseType(inTypeAlloc, inN, inModel)
{ }


#endif // Beagle_ContainerT_hpp

