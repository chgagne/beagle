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
 *  \file    UniformBag.hpp
 *  \brief   Definition of class UniformBag.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 22, 2001
 *
 *  $Id: UniformBag.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_UniformBag_hpp
#define Beagle_UniformBag_hpp

#include <vector>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/object_cast.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/Bag.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/UnifBagAllocT.hpp"


namespace Beagle {

class UnifBagAlloc;
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class UniformBagT;

/*!
 *  \brief Basic Beagle uniform bag data structure, which is a vector of uniform smart pointers.
 *
 *  Note that UniformBag inherit from a STL vector of pointer. So the uniformity of the
 *  bag is not insured if mutating methods of vector are used (such push_back and insert) to modify
 *  the content of the uniform bag. The user should always use the method resize to modify the
 *  size of the uniform bag (to enlarge or shrink it) and the user should never insert of modify
 *  handles of the uniform bag unless he really knows what he's doing.
 */
class UniformBag : public Bag {

public:

  // Nested standard Beagle Object types
  //! Uniform bag allocator type.
  typedef UnifBagAlloc
          Alloc;
  //! Uniform bag handle type.
  typedef PointerT<UniformBag,Bag::Handle>
          Handle;
  //! Uniform bag mixed bag type.
  typedef BagT<UniformBag,Bag::MixedBag>
          MixedBag;
  //! Uniform bag uniform bag type.
  typedef UniformBagT<UniformBag,Bag::UnifBag>
          UnifBag;

  explicit UniformBag(unsigned int inN=0);
  explicit UniformBag(unsigned int inN,const Object& inModel);
  explicit UniformBag(Object::Alloc::Handle inTypeAlloc,unsigned int inN=0);
  explicit UniformBag(Object::Alloc::Handle inTypeAlloc,unsigned int inN,const Object& inModel);
           UniformBag(const UniformBag& inOriginal);
  virtual ~UniformBag() { }  //!< \brief Destructor.

  UniformBag& operator=(const UniformBag& inOriginal);

  /*!
   *  \brief Get the allocator of the instance contained in to uniform bag.
   *  \return An handle to the type allocator.
   */
  inline Object::Alloc::Handle getTypeAlloc() const
  {
    return mTypeAlloc;
  }

          void convertIntoBag(Bag& outBag);
  virtual void read(InputStream& ioIS);
          void resize(unsigned int inN);
          void resize(unsigned int inN, const Object& inModel);
  virtual void write(OutputStream& ioOS) const;

private:
  Object::Alloc::Handle mTypeAlloc;  //!< Handle to the allocator of the contained objects.

};

}

#endif // Beagle_UniformBag_hpp

