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
 *  \file    beagle/Allocator.hpp
 *  \brief   Definition of abstract class Allocator.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 16:47:56 $
 */

#ifndef Beagle_Allocator_hpp
#define Beagle_Allocator_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"


namespace Beagle {

// Forward declarations.
template <class T, class BaseType> class AbstractAllocT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class ContainerT;

/*!
 *  \brief Basic Beagle allocator abstract class.
 */
class Allocator : public Object {

public:

  // Nested standard Beagle Object types
  //! Allocator allocator type.
  typedef AbstractAllocT<Allocator,Object::Alloc>
          Alloc;
  //! Allocator handle type.
  typedef PointerT<Allocator,Object::Handle>
          Handle;
  //! Allocator bag type.
  typedef ContainerT<Allocator,Object::Bag>
          Bag;

           Allocator() { }
  virtual ~Allocator() { }

  virtual Object* allocate() const;
  virtual Object* clone(const Object& inOrigObj) const;
  virtual void    copy(Object& outCopyObj, const Object& inOrigObj) const;

};

}

#endif // Beagle_Allocator_hpp

