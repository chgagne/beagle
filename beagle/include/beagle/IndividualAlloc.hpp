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
 *  \file    IndividualAlloc.hpp
 *  \brief   Definition of the class IndividualAlloc.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    March 05, 2002
 *
 *  $Id: IndividualAlloc.hpp,v 1.2 2002/03/18 19:54:45 cgagne Exp cgagne $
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
#include "beagle/Bag.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/UnifBagAllocT.hpp"
#include "beagle/Genotype.hpp"
#include "beagle/Individual.hpp"

namespace Beagle {

/*!
 *  \brief Individual specific allocator type.
 */
class IndividualAlloc : public UniformBag::Alloc {

public:

  // Nested standard Beagle Object types
  //! IndividualAlloc allocator type.
  typedef AllocatorT<IndividualAlloc,Genotype::UnifBag::Alloc::Alloc>
          Alloc;
  //! IndividualAlloc handle type.
  typedef PointerT<IndividualAlloc,Genotype::UnifBag::Alloc::Handle>
          Handle;
  //! IndividualAlloc mixed bag type.
  typedef BagT<IndividualAlloc,Genotype::UnifBag::Alloc::MixedBag>
          MixedBag;
  //! IndividualAlloc uniform bag type.
  typedef UniformBagT<IndividualAlloc,Genotype::UnifBag::Alloc::UnifBag>
          UnifBag;

  explicit IndividualAlloc(Fitness::Alloc::Handle inFitnessAlloc);
  explicit IndividualAlloc(Genotype::Alloc::Handle inIndividualAlloc,
                           Fitness::Alloc::Handle inFitnessAlloc);
  virtual ~IndividualAlloc() { }  //!< \brief Destructor.

  virtual Object* allocate() const;
  virtual Object* clone(const Object& inOrigObj) const;
  virtual void    copy(Object& outCopyObj, const Object& inOrigObj) const;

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
  inline const Genotype::Alloc::Handle getUnifBagTypeAlloc() const
  {
    return object_cast<const Genotype::Alloc>(mUnifBagTypeAlloc);
  }

  /*!
   *  \brief Get the genotype allocator.
   *  \return Handle to the genotype allocator.
   */
  inline Genotype::Alloc::Handle getUnifBagTypeAlloc()
  {
    return object_cast<Genotype::Alloc>(mUnifBagTypeAlloc);
  }

  /*!
   *  \brief Set the genotype allocator.
   *  \param inGenotypeAlloc The new genotype allocator.
   */
  inline void setUnifBagTypeAlloc(Genotype::Alloc::Handle inGenotypeAlloc)
  {
    mUnifBagTypeAlloc = inGenotypeAlloc;
  }

protected:
  Fitness::Alloc::Handle mFitnessAlloc;  //!< Fitness allocator.

public:
  IndividualAlloc();  // Prohibited constructor!

};

}

#endif // Beagle_IndividualAlloc_hpp
