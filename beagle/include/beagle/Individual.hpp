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
 *  \file    Individual.hpp
 *  \brief   Definition of the class Individual.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    January 29, 2002
 *
 *  $Id: Individual.hpp,v 1.7 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Individual_hpp
#define Beagle_Individual_hpp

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
#include "beagle/Fitness.hpp"

namespace Beagle {

// Forward declaration.
class IndividualAlloc;


/*!
 *  \brief An individual inherits from a uniform bag of genotypes and has a fitness member.
 */
class Individual : public Genotype::UnifBag {

public:

  // Nested standard Beagle Object types
  //! Individual allocator type.
  typedef IndividualAlloc
          Alloc;
  //! Individual handle type.
  typedef PointerT<Individual,Genotype::UnifBag::Handle>
          Handle;
  //! Individual mixed bag type.
  typedef BagT<Individual,Genotype::UnifBag::MixedBag>
          MixedBag;
  //! Individual uniform bag type.
  typedef UniformBagT<Individual,Genotype::UnifBag::UnifBag>
          UnifBag;

  explicit Individual(Fitness::Alloc::Handle inFitnessAlloc,
                      unsigned int inN, const Genotype& inModel=Genotype());
  explicit Individual(Genotype::Alloc::Handle inGenotypeAlloc,
                      Fitness::Alloc::Handle inFitnessAlloc,
                      unsigned int inN=0, const Genotype& inModel=Genotype());
           Individual(const Individual& inRightIndividual);
  virtual ~Individual() { }  //!< \brief Destructor.

  Individual& operator=(const Individual& inRightIndividual);

  /*!
   *  \brief Get the fitness value of the individual.
   *  \return Fitness value.
   */
  inline const Fitness::Handle getFitness() const
  {
    return mFitness;
  }

  /*!
   *  \brief Get the fitness value of the individual.
   *  \return Fitness value.
   */
  inline Fitness::Handle getFitness()
  {
    return mFitness;
  }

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
  inline void setFitness(Fitness::Handle inFitness)
  {
    mFitness = inFitness;
  }

  /*!
   *  \brief Set the fitness value of the individual.
   *  \param inFitness Set the fitness value.
   */
  inline void setFitnessAlloc(Fitness::Alloc::Handle inFitnessAlloc)
  {
    mFitnessAlloc = inFitnessAlloc;
  }

  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isIdentical(const Individual& inRightIndiv) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

protected:
  Fitness::Alloc::Handle mFitnessAlloc;  //!< Fitness allocator.
  Fitness::Handle        mFitness;       //!< Fitness value of the current individual.

public:
  Individual();  // Prohibited constructor!

};

}

#endif // Beagle_Individual_hpp
