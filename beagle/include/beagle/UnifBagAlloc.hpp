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
 *  \file    UnifBagAlloc.hpp
 *  \brief   Definition of class UnifBagAlloc.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 22, 2001
 *
 *  $Id: UnifBagAlloc.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_UnifBagAlloc_hpp
#define Beagle_UnifBagAlloc_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Bag.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UniformBagT.hpp"

namespace Beagle {

template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class UniformBagT;


/*!
 *  \brief Templated class defining a T-type uniform bag allocator, derived from a U-type allocator.
 */
class UnifBagAlloc : public Bag::Alloc {

public:

  // Nested standard Beagle Object types
  //! UnifBagAlloc allocator type.
  typedef AllocatorT<UnifBagAlloc,Bag::Alloc::Alloc>
          Alloc;
  //! UnifBagAlloc handle type.
  typedef PointerT<UnifBagAlloc,Bag::Alloc::Handle>
          Handle;
  //! UnifBagAlloc mixed bag type.
  typedef BagT<UnifBagAlloc,Bag::Alloc::MixedBag>
          MixedBag;
  //! UnifBagAlloc uniform bag type.
  typedef UniformBagT<UnifBagAlloc,Bag::Alloc::UnifBag>
          UnifBag;

           UnifBagAlloc();
  explicit UnifBagAlloc(Object::Alloc::Handle inUnifBagTypeAlloc);
  virtual ~UnifBagAlloc() { }  //!< \brief Destructor.

  virtual Object* allocate() const;
  virtual Object* clone(const Object& inOrigObj) const;
  virtual void    copy(Object& outCopyObj, const Object& inOrigObj) const;

  /*!
   *  \brief Get the uniform bag contained type allocator.
   *  \return Constant handle to the uniform bag contained type allocator.
   */
  inline const Object::Alloc::Handle getUnifBagTypeAlloc() const
  {
    return mUnifBagTypeAlloc;
  }

  /*!
   *  \brief Get the uniform bag contained type allocator.
   *  \return Handle to the uniform bag contained type allocator.
   */
  inline Object::Alloc::Handle getUnifBagTypeAlloc()
  {
    return mUnifBagTypeAlloc;
  }

  /*!
   *  \brief Set the uniform bag contained type allocator.
   *  \param inUnifBagTypeAlloc The new uniform bag contained type allocator.
   */
  inline void setUnifBagTypeAlloc(Object::Alloc::Handle inUnifBagTypeAlloc)
  {
    mUnifBagTypeAlloc = inUnifBagTypeAlloc;
  }

protected:
  Object::Alloc::Handle mUnifBagTypeAlloc;  //!< Uniform bag type allocator handle.

};

}

#endif // Beagle_UnifBagAllocT_hpp

