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
 *  \file   beagle/IndividualAlloc.hpp
 *  \brief  Definition of the class IndividualAlloc.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2003/03/19 21:21:51 $
 */

#ifndef Beagle_IndividualAlloc_hpp
#define Beagle_IndividualAlloc_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/ContainerAllocator.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/ContainerAllocatorT.hpp"
#include "beagle/Genotype.hpp"
#include "beagle/Individual.hpp"

namespace Beagle {

/*!
 *  \brief Individual specific allocator type.
 */
class IndividualAlloc : public Container::Alloc {

public:

  //! IndividualAlloc allocator type.
  typedef AllocatorT<IndividualAlloc,Genotype::Bag::Alloc::Alloc>
          Alloc;
  //! IndividualAlloc handle type.
  typedef PointerT<IndividualAlloc,Genotype::Bag::Alloc::Handle>
          Handle;
  //! IndividualAlloc bag type.
  typedef ContainerT<IndividualAlloc,Genotype::Bag::Alloc::Bag>
          Bag;

  explicit IndividualAlloc(Fitness::Alloc::Handle  inFitnessAlloc,
                           Genotype::Alloc::Handle inIndividualAlloc=NULL);
  virtual ~IndividualAlloc() { }

  virtual Object*    allocate() const;
  virtual Object*    clone(const Object& inOrigObj) const;
  virtual Container* cloneData(const Container& inOrigContainer) const;
  virtual void       copy(Object& outCopyObj, const Object& inOrigObj) const;
  virtual void       copyData(Container& outCopyContainer, const Container& inOrigContainer) const;

  /*!
   *  \brief Get the fitness allocator of the individual.
   *  \return Fitness allocator.
   */
  inline const Fitness::Alloc::Handle getFitnessAlloc() const
  {
    return mFitnessAlloc;
  }

  /*!
   *  \brief Get the fitness allocator of the individual.
   *  \return Fitness allocator.
   */
  inline Fitness::Alloc::Handle getFitnessAlloc()
  {
    return mFitnessAlloc;
  }

  /*!
   *  \brief Set the fitness value of the individual.
   *  \param inFitness Set the fitness value.
   */
  inline void setFitnessAlloc(Fitness::Alloc::Handle inFitnessAlloc)
  {
    mFitnessAlloc = inFitnessAlloc;
  }

  /*!
   *  \brief Get the genotype allocator.
   *  \return Constant handle to the genotype allocator.
   */
  inline const Genotype::Alloc::Handle getContainerTypeAlloc() const
  {
    return castHandleT<const Genotype::Alloc>(mContainerTypeAlloc);
  }

  /*!
   *  \brief Get the genotype allocator.
   *  \return Handle to the genotype allocator.
   */
  inline Genotype::Alloc::Handle getContainerTypeAlloc()
  {
    return castHandleT<Genotype::Alloc>(mContainerTypeAlloc);
  }

  /*!
   *  \brief Set the genotype allocator.
   *  \param inGenotypeAlloc The new genotype allocator.
   */
  inline void setContainerTypeAlloc(Genotype::Alloc::Handle inGenotypeAlloc)
  {
    mContainerTypeAlloc = inGenotypeAlloc;
  }

protected:
  Fitness::Alloc::Handle mFitnessAlloc;  //!< Fitness allocator.

public:
  IndividualAlloc();  // Prohibited constructor!

};

}

#endif // Beagle_IndividualAlloc_hpp
