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
 *  \file    AbstractUnifBagAllocT.hpp
 *  \brief   Definition of class template AbstractUnifBagAllocT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 22, 2001
 *
 *  $Id: AbstractUnifBagAllocT.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_AbstractUnifBagAllocT_hpp
#define Beagle_AbstractUnifBagAllocT_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UnifBagAlloc.hpp"


namespace Beagle {

/*!
 *  \brief Templated class defining an uniform bag allocator of an abstract T-type.
 *  \param T The uniform bag abstract type allocated.
 *  \param BaseType The base type from which the actual allocator type is derived.
 *  \param ContainedAllocType Contained (abstract) type allocator used to fill the uniform bags.
 */
template <class T, class BaseType, class ContainedAllocType>
class AbstractUnifBagAllocT : public BaseType {

public:

  // Nested standard Beagle Object types
  //! AbstractUnifBagAllocT allocator type.
  typedef AllocatorT<AbstractUnifBagAllocT<T,BaseType,ContainedAllocType>,typename BaseType::Alloc>
          Alloc;
  //! AbstractUnifBagAllocT handle type.
  typedef PointerT<AbstractUnifBagAllocT<T,BaseType,ContainedAllocType>,typename BaseType::Handle>
          Handle;
  //! AbstractUnifBagAllocT mixed bag type.
  typedef BagT<AbstractUnifBagAllocT<T,BaseType,ContainedAllocType>,typename BaseType::MixedBag>
          MixedBag;
  //! AbstractUnifBagAllocT uniform bag type.
  typedef UniformBagT<AbstractUnifBagAllocT<T,BaseType,ContainedAllocType>,
                                            typename BaseType::UnifBag>
          UnifBag;

  explicit AbstractUnifBagAllocT(typename ContainedAllocType::Handle inUnifBagTypeAlloc);
  virtual ~AbstractUnifBagAllocT() { }  //!< \brief Destructor.

private:
  AbstractUnifBagAllocT() { }  //!< \brief Constructor prohibited.

};

}


/*!
 *  \brief Constructor of a T-type uniform bag allocator.
 *  \param inUnifBagTypeAlloc Type allocator given to the uniform bag allocated.
 */
template <class T, class BaseType, class ContainedAllocType>
Beagle::AbstractUnifBagAllocT<T,BaseType,ContainedAllocType>::AbstractUnifBagAllocT(
  typename ContainedAllocType::Handle inUnifBagTypeAlloc) :
  BaseType(mUnifBagTypeAlloc)
{ }


#endif // Beagle_AbstractUnifBagAllocT_hpp

