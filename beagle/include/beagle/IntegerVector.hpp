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
 *  \file    beagle/IntegerVector.hpp
 *  \brief   Definition of the class IntegerVector.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:47:59 $
 */

#ifndef Beagle_IntegerVector_hpp
#define Beagle_IntegerVector_hpp

#include <vector>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"


namespace Beagle {

/*!
 *  \brief Population size parameter class.
 */
class IntegerVector : public Object,
                      public std::vector<unsigned int> {

public:

  // Nested standard Beagle Object types
  //! IntegerVector allocator type.
  typedef AllocatorT<IntegerVector,Object::Alloc>
          Alloc;
  //! IntegerVector handle type.
  typedef PointerT<IntegerVector,Object::Handle>
          Handle;
  //! IntegerVector bag type.
  typedef ContainerT<IntegerVector,Object::Bag>
          Bag;

  explicit IntegerVector(unsigned int inSize=0, unsigned int inValue=0);
  virtual ~IntegerVector() { }

  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

};

}

#endif // Beagle_IntegerVector_hpp
