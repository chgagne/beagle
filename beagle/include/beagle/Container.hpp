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
 *  \file    beagle/Container.hpp
 *  \brief   Definition of class Container.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:47:56 $
 */

#ifndef Beagle_Container_hpp
#define Beagle_Container_hpp

#include <vector>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/ContainerAllocator.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

namespace Beagle {

// Forward declarations.
class ContainerAllocator;
template <class T, class BaseType> class ContainerT;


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
 *  \brief Basic Beagle container data structure, which is a vector of smart pointers.
 */
class Container : public Object, public std::vector<Object::Handle> {

public:

  // Nested standard Beagle Object types
  //! Container allocator type.
  typedef ContainerAllocator
          Alloc;
  //! Container handle type.
  typedef PointerT<Container,Object::Handle>
          Handle;
  //! Container bag type.
  typedef ContainerT<Container,Object::Bag>
          Bag;

  explicit Container(Object::Alloc::Handle inTypeAlloc=NULL,
                     unsigned int inN=0);
  explicit Container(Object::Alloc::Handle inTypeAlloc,
                     unsigned int inN,
                     const Object& inModel);
           Container(const Container& inOriginal);
  virtual ~Container() { }

  Container& operator=(const Container& inOriginal);

  /*!
   *  \brief Access to a constant handle to the Nth element of the container.
   *  \param inN Indice of the constant pointer to get.
   *  \return Constant pointer at the indice N.
   */
  inline const Object::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return std::vector<Pointer>::operator[](inN);
  }

  /*!
   *  \brief Acces to an handle the Nth element of the container.
   *  \param inN Indice of the pointer to get.
   *  \return Pointer at the indice N.
   */
  inline Object::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return std::vector<Pointer>::operator[](inN);
  }

  /*!
   *  \brief Get the container data type allocator.
   *  \return An handle to the type allocator.
   */
  inline const Object::Alloc::Handle getTypeAlloc() const
  {
    return mTypeAlloc;
  }

  /*!
   *  \brief Get the container data type allocator.
   *  \return An handle to the type allocator.
   */
  inline Object::Alloc::Handle getTypeAlloc()
  {
    return mTypeAlloc;
  }

  /*!
   *  \brief Set the container data type allocator.
   *  \param An handle to the new type allocator.
   */
  inline void setTypeAlloc(Object::Alloc::Handle inTypeAlloc)
  {
    mTypeAlloc = inTypeAlloc;
  }

  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
          void resize(unsigned int inN);
          void resize(unsigned int inN, const Object& inModel);
  virtual void write(OutputStream& ioOS) const;

private:
  Object::Alloc::Handle mTypeAlloc;  //!< Handle to the allocator of the contained objects.

};

}

#endif // Beagle_Container_hpp
