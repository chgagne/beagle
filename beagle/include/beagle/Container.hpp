/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/Container.hpp
 *  \brief  Container class for implementing the Bag data type.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.10 $
 *  $Date: 2003/03/19 21:21:50 $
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
 *  \brief Basic container data structure, implemented as a vector of smart pointers.
 *
 *  Containers can have a type allocator for managing new elements.
 *  If this allocator is NULL, then the container is heterogeneous. It can contain any type
 *  of object. Otherwise, the container is said to be typed, and resizing will allocate
 *  new objects of the specified type. Note however, that the uniformity of the container is not
 *  insured for mutating methods inherited from std::vector (e.g. push_back and insert). The user
 *  should restrain to method resize to modify (enlarge or reduce) the size of a typed container.
 *  The user should also never insert of modify handles of the typed container unless he really
 *  knows what he's doing.
 */
class Container : public Object, public std::vector<Object::Handle> {

public:

  //! Container's allocator type.
  typedef ContainerAllocator
          Alloc;
  //! Container's handle type.
  typedef PointerT<Container,Object::Handle>
          Handle;
  //! Container's bag type.
  typedef ContainerT<Container,Object::Bag>
          Bag;

  explicit Container(Object::Alloc::Handle inTypeAlloc=NULL,
                     unsigned int inN=0);
  explicit Container(Object::Alloc::Handle inTypeAlloc,
                     unsigned int inN,
                     const Object& inModel);
  virtual ~Container() { }

  /*!
   *  \brief  Standard const operator for accessing elements by index.
   *  \param  inN Index of element (first is 0).
   *  \return Smart pointer to element.
   */
  inline const Object::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return std::vector<Pointer>::operator[](inN);
  }

  /*!
   *  \brief Standard  operator for accessing elements by index.
   *  \param inN Index of element (first is 0).
   *  \return Smart pointer to element.
   */
  inline Object::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return std::vector<Pointer>::operator[](inN);
  }

  /*!
   *  \brief Get the container's data type allocator (const version).
   *  \return Smart pointer to type allocator.
   */
  inline const Object::Alloc::Handle getTypeAlloc() const
  {
    return mTypeAlloc;
  }

  /*!
   *  \brief Get the container's data type allocator.
   *  \return Smart pointer to type allocator.
   */
  inline Object::Alloc::Handle getTypeAlloc()
  {
    return mTypeAlloc;
  }

  /*!
   *  \brief Set the container's data type allocator.
   *  \param inTypeAlloc Smart pointer to the new type allocator.
   */
  inline void setTypeAlloc(Object::Alloc::Handle inTypeAlloc)
  {
    mTypeAlloc = inTypeAlloc;
  }

  virtual void copyData(const Container& inOriginalContainer);
  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
          void resize(unsigned int inN);
          void resize(unsigned int inN, const Object& inModel);
  virtual void write(OutputStream& ioOS) const;

private:
  Object::Alloc::Handle mTypeAlloc;  //!< Smart pointer to allocator for new elements.

};

}

#endif // Beagle_Container_hpp
