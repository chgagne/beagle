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
 *  \file    Allocator.hpp
 *  \brief   Definition of abstract class Allocator.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 21, 2001
 *
 *  $Id: Allocator.hpp,v 1.7 2002/03/18 19:54:45 cgagne Exp cgagne $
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
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class AbstractUnifBagT;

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
  //! Allocator mixed bag type.
  typedef BagT<Allocator,Object::MixedBag>
          MixedBag;
  //! Allocator uniform bag type.
  typedef AbstractUnifBagT<Allocator,Object::UnifBag>
          UnifBag;

           Allocator() { }  //!< \brief Constructor.
  virtual ~Allocator() { }  //!< \brief Destructor.

  virtual Object* allocate() const;
  virtual Object* clone(const Object& inOrigObj) const;
  virtual void    copy(Object& outCopyObj, const Object& inOrigObj) const;

};

}

#endif // Beagle_Allocator_hpp

