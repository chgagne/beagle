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
 *  \file    IndividualAllocT.hpp
 *  \brief   Implementation of the class template IndividualAllocT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    March 06, 2002
 *
 *  $Id: IndividualAllocT.hpp,v 1.2 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_IndividualAllocT_hpp
#define Beagle_IndividualAllocT_hpp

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
#include "beagle/IndividualAlloc.hpp"
#include "beagle/Genotype.hpp"
#include "beagle/Fitness.hpp"

namespace Beagle {


/*!
 *  \brief Allocator template class for individual derived types.
 *  \param T The individual type allocated.
 *  \param BaseType The base type from which the actual allocator type is derived.
 *  \param GenotypeAllocType Genotype allocator type used to fill the individuals.
 */
template <class T, class BaseType, class GenotypeAllocType>
class IndividualAllocT : public BaseType {

public:

  // Nested standard Beagle Object types
  //! IndividualAllocT allocator type.
  typedef AllocatorT<IndividualAllocT<T,BaseType,GenotypeAllocType>,typename BaseType::Alloc>
          Alloc;
  //! IndividualAllocT handle type.
  typedef PointerT<IndividualAllocT<T,BaseType,GenotypeAllocType>,typename BaseType::Handle>
          Handle;
  //! IndividualAllocT mixed bag type.
  typedef BagT<IndividualAllocT<T,BaseType,GenotypeAllocType>,typename BaseType::MixedBag>
          MixedBag;
  //! IndividualAllocT uniform bag type.
  typedef UniformBagT<IndividualAllocT<T,BaseType,GenotypeAllocType>,typename BaseType::UnifBag>
          UnifBag;

  explicit IndividualAllocT(Fitness::Alloc::Handle inFitnessAlloc);
  explicit IndividualAllocT(typename GenotypeAllocType::Handle inGenotypeAllocType,
                            Fitness::Alloc::Handle inFitnessAlloc);
  virtual ~IndividualAllocT() { }  //!< \brief Destructor.

  virtual Object* allocate() const;
  virtual Object* clone(const Object& inOrigObj) const;
  virtual void    copy(Object& outCopyObj, const Object& inOrigObj) const;

  /*!
   *  \brief Get the genotype allocator.
   *  \return Constant handle to the genotype allocator.
   */
  inline const typename GenotypeAllocType::Handle getUnifBagTypeAlloc() const
  {
    return object_cast<const GenotypeAllocType>(mUnifBagTypeAlloc);
  }

  /*!
   *  \brief Get the uniform bag contained type allocator.
   *  \return Handle to the uniform bag contained type allocator.
   */
  inline typename GenotypeAllocType::Handle getUnifBagTypeAlloc()
  {
    return object_cast<GenotypeAllocType>(mUnifBagTypeAlloc);
  }

  /*!
   *  \brief Set the uniform bag contained type allocator.
   *  \param inUnifBagTypeAlloc The new uniform bag contained type allocator.
   */
  inline void setUnifBagTypeAlloc(typename GenotypeAllocType::Handle inGenotypeAllocType)
  {
    mUnifBagTypeAlloc = inGenotypeAllocType;
  }

  IndividualAllocT() { }  //!< \brief Prohibited constructor!

};

}


/*!
 *  \brief Constructor of individual allocator.
 *  \param inFitnessAlloc Fitness type allocator.
 */
template <class T, class BaseType, class GenotypeAllocType>
Beagle::IndividualAllocT<T,BaseType,GenotypeAllocType>::IndividualAllocT(
  Beagle::Fitness::Alloc::Handle inFitnessAlloc) :
  BaseType(new GenotypeAllocType, inFitnessAlloc)
{ }


/*!
 *  \brief Constructor of individual allocator.
 *  \param inGenotypeAlloc Type allocator given to the genotype allocated.
 *  \param inFitnessAlloc Fitness type allocator.
 */
template <class T, class BaseType, class GenotypeAllocType>
Beagle::IndividualAllocT<T,BaseType,GenotypeAllocType>::IndividualAllocT(
  typename GenotypeAllocType::Handle inGenotypeAlloc,
  Beagle::Fitness::Alloc::Handle inFitnessAlloc) :
  BaseType(inGenotypeAlloc,inFitnessAlloc)
{ }


/*!
 *  \brief  Allocate a new individual and the heap by giving it the type allocator.
 *  \return Pointer to the allocated individual.
 */
template <class T, class BaseType, class GenotypeAllocType>
Beagle::Object* Beagle::IndividualAllocT<T,BaseType,GenotypeAllocType>::allocate() const
{
#if Beagle_NoDebug == 0
  T* lT = new T(object_cast<GenotypeAllocType>(mUnifBagTypeAlloc), mFitnessAlloc);
  if(!lT) throw Beagle_InternalExceptionM("Out of memory");
  return lT;
#else // Beagle_NoDebug == 0
  return new T(object_cast<GenotypeAllocType>(mUnifBagTypeAlloc), mFitnessAlloc);
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief  Allocate a new individual on the heap that is a clone an existing individual.
 *  \param  inOrigObj Constant reference to the original individual object to clone.
 *  \return Pointer to the allocated individual.
 */
template <class T, class BaseType, class GenotypeAllocType>
Beagle::Object* Beagle::IndividualAllocT<T,BaseType,GenotypeAllocType>::clone(
  const Beagle::Object& inOrigObj) const
{
#if Beagle_NoDebug == 0
  T* lT = new T(object_cast<const T&>(inOrigObj));
  if(!lT) throw Beagle_InternalExceptionM("Out of memory");
  return lT;
#else // Beagle_NoDebug == 0
  return new T(object_cast<const T&>(inOrigObj));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief Copy a individual into another.
 *  \param outCopyObj Constant reference to the original individual to copy.
 *  \param inOrigObj  Reference to the individual that is a copy of the original.
 */
template <class T, class BaseType, class GenotypeAllocType>
void Beagle::IndividualAllocT<T,BaseType,GenotypeAllocType>::copy(
  Beagle::Object& outCopyObj, const Beagle::Object& inOrigObj) const
{
  T& lCopyT = object_cast<T&>(outCopyObj);
  const T& lOrigT = object_cast<const T&>(inOrigObj);
  lCopyT = lOrigT;
}


#endif // Beagle_IndividualAlloc_hpp
