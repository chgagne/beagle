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
 *  \file    Bag.hpp
 *  \brief   Definition of class Bag.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 20, 2001
 *
 *  $Id: Bag.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Bag_hpp
#define Beagle_Bag_hpp

#include <vector>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

namespace Beagle {

template <class T, class BaseType> class BagT;
template <class T, class BaseType> class UniformBagT;

/*!
 *  \brief Basic Beagle bag data structure, which is a vector of smart pointers.
 */
class Bag : public Object,
            public std::vector<Pointer> {

public:

  // Nested standard Beagle Object types
  //! Bag allocator type.
  typedef AllocatorT<Bag,Object::Alloc>
          Alloc;
  //! Bag handle type.
  typedef PointerT<Bag,Object::Handle>
          Handle;
  //! Bag mixed bag type.
  typedef BagT<Bag,Object::MixedBag>
          MixedBag;
  //! Bag uniform bag type.
  typedef UniformBagT<Bag,Object::UnifBag>
          UnifBag;

  explicit Bag(unsigned int inN=0, const Object::Handle& inPtr=Object::Handle());
  virtual ~Bag() { }  //!< \brief Destructor.

  /*!
   *  \brief Acces to an handle the Nth element of the Bag.
   *  \param inN Indice of the pointer to get.
   *  \return Pointer at the indice N.
   */
  inline Object::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return std::vector<Pointer>::operator[](inN);
  }

  /*!
   *  \brief Access to a constant handle to the Nth element of the Bag.
   *  \param inN Indice of the constant pointer to get.
   *  \return Constant pointer at the indice N.
   */
  inline const Object::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return std::vector<Pointer>::operator[](inN);
  }

  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

};

}

#endif // Beagle_Bag_hpp
