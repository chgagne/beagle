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
 *  \file    UniformBagT.hpp
 *  \brief   Definition of template UniformBagT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 22, 2001
 *
 *  $Id: UniformBagT.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_UniformBagT_hpp
#define Beagle_UniformBagT_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Bag.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UnifBagAlloc.hpp"


namespace Beagle {

template <class T, class BaseType, class ContainedAllocType> class UnifBagAllocT;

/*!
 *  Note that UniformBag inherit from a STL vector of pointer. So the uniformity of the
 *  bag is not insured if mutating methods of vector are used (such push_back and insert) to modify
 *  the content of the uniform bag. The user should always use the method resize to modify the
 *  size of the uniform bag (to enlarge or shrink it) and the user should never insert of modify
 *  handles of the uniform bag unless he really knows what he's doing.
 *
 *  \brief Templated class defining a T-type uniform bag, inheriting from BaseType uniform bag.
 *  \param T Type of the values contained.
 *  \param BaseType Base type from which the actual uniform bag type is derived.
 */
template <class T, class BaseType>
class UniformBagT : public BaseType {

public:
  // Nested standard Beagle Object types
  //! UniformBagT allocator type.
  typedef UnifBagAllocT<UniformBagT<T,BaseType>,typename BaseType::Alloc,typename T::Alloc>
          Alloc;
  //! UniformBagT handle type.
  typedef PointerT<UniformBagT<T,BaseType>,typename BaseType::Handle>
          Handle;
  //! UniformBagT mixed bag type.
  typedef BagT<UniformBagT<T,BaseType>,typename BaseType::MixedBag>
          MixedBag;
  //! UniformBagT uniform bag type.
  typedef UniformBagT<UniformBagT<T,BaseType>,typename BaseType::UnifBag>
          UnifBag;

  explicit UniformBagT(unsigned int inN=0);
  explicit UniformBagT(unsigned int inN, const T& inModel);
  explicit UniformBagT(typename T::Alloc::Handle inTypeAlloc, unsigned int inN=0);
  explicit UniformBagT(typename T::Alloc::Handle inTypeAlloc,unsigned int inN, const T& inModel);
  virtual ~UniformBagT() { }  //!< \brief Destructor.

  /*!
   *  \brief Acces to an handle the Nth element of the UniformBagT.
   *  \param inN Indice of the handle (T::Handle) to get.
   *  \return Pointer (T::Handle) at the indice N.
   */
  inline typename T::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return object_cast<T>( std::vector<Pointer>::operator[](inN) );
  }

  /*!
   *  \brief Access to a constant handle to the Nth element of the UniformBagT.
   *  \param inN Indice of the constant handle (T::Handle) to get.
   *  \return Constant handle (T::Handle) at the indice N.
   */
  inline const typename T::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return object_cast<T>( std::vector<Pointer>::operator[](inN) );
  }

  /*!
   *  \brief Convert the uniform bag into a T::MixedBag.
   *  \param outBag Result of the conversion of the uniform bag.
   */
  inline void convertIntoBag(typename T::MixedBag& outBag)
  {
    UniformBag::convertIntoBag(outBag);
  }

  /*!
   *  \brief Get the allocator of the instance contained in to uniform bag.
   *  \return An handle to the type allocator.
   */
  inline typename T::Alloc::Handle getTypeAlloc() const
  {
    return object_cast<typename T::Alloc>(UniformBag::getTypeAlloc());
  }

  /*!
   *  \brief Resize the uniform bag by allocating object if necessary
   *  \param inN New size of the uniform bag.
   */
  inline void resize(unsigned int inN)
  {
    UniformBag::resize(inN);
  }

  /*!
   *  \brief Resize the uniform bag by allocating object if necessary
   *  \param inN New size of the uniform bag.
   *  \param inModel Model of object to use to allocate the new value of the uniform bag.
   */
  inline void resize(unsigned int inN, const T& inModel)
  {
    UniformBag::resize(inN,inModel);
  }

};

}


/*!
 *  \brief Construct a bag of the size given, that is fill of an homogeneous types.
 *  \param inN Initial size of the bag.
 */
template <class T, class BaseType>
Beagle::UniformBagT<T,BaseType>::UniformBagT(unsigned int inN) :
  BaseType(new typename T::Alloc, inN)
{ }


/*!
 *  \brief Construct a bag of the size given, that is fill of an homogeneous types.
 *  \param inN Initial size of the bag.
 *  \param inModel Model of object to use to allocate the new value of the uniform bag.
 */
template <class T, class BaseType>
Beagle::UniformBagT<T,BaseType>::UniformBagT(unsigned int inN, const T& inModel) :
  BaseType(new typename T::Alloc, inN, inModel)
{ }


/*!
 *  \brief Construct a bag of the size given, that is fill of an homogeneous types.
 *  \param inTypeAlloc Allocator use to fill the uniform bag.
 *  \param inN Initial size of the bag.
 */
template <class T, class BaseType>
Beagle::UniformBagT<T,BaseType>::UniformBagT(typename T::Alloc::Handle inTypeAlloc,
                                             unsigned int inN) :
  BaseType(inTypeAlloc, inN)
{ }


/*!
 *  \brief Construct a bag of the size given, that is fill of an homogeneous types.
 *  \param inTypeAlloc Allocator use to fill the uniform bag.
 *  \param inN Initial size of the bag.
 *  \param inModel Model of object to use to allocate the new value of the uniform bag.
 */
template <class T, class BaseType>
Beagle::UniformBagT<T,BaseType>::UniformBagT(typename T::Alloc::Handle inTypeAlloc,
                                             unsigned int inN, const T& inModel) :
  BaseType(inTypeAlloc, inN, inModel)
{ }


#endif // Beagle_UniformBagT_hpp

