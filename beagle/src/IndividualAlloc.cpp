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
 *  \file    beagle/src/IndividualAlloc.cpp
 *  \brief   Source code of class IndividualAlloc.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/06/12 21:09:21 $
 */

#include "beagle/IndividualAlloc.hpp"
#include "beagle/Individual.hpp"
#include "beagle/Genotype.hpp"

using namespace Beagle;


/*!
 *  \brief Default constructor of IndividualAlloc prohibited!
 */
IndividualAlloc::IndividualAlloc()
{
  throw Beagle_ObjectExceptionM("Illegal call to the default constructor of IndividualAlloc!");
}


/*!
 *  \brief Constructor of individual allocator.
 *  \param inFitnessAlloc Fitness type allocator.
 *  \param inGenotypeAlloc Type allocator given to the genotype allocated.
 */
IndividualAlloc::IndividualAlloc(Fitness::Alloc::Handle inFitnessAlloc,
                                 Genotype::Alloc::Handle inGenotypeAlloc) :
  Container::Alloc(inGenotypeAlloc),
  mFitnessAlloc(inFitnessAlloc)
{ }


/*!
 *  \brief  Allocate a new individual and the heap by giving it the type allocator.
 *  \return Pointer to the allocated individual.
 */
Object* IndividualAlloc::allocate() const
{
#if Beagle_NoDebug == 0
  Individual* lIndividual =
    new Individual(mFitnessAlloc, castHandleT<Genotype::Alloc>(mContainerTypeAlloc));
  if(!lIndividual) throw Beagle_InternalExceptionM("Out of memory");
  return lIndividual;
#else // Beagle_NoDebug == 0
  return new Individual(mFitnessAlloc, castHandleT<Genotype::Alloc>(mContainerTypeAlloc));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief  Allocate a new individual on the heap that is a clone an existing individual.
 *  \param  inOrigObj Constant reference to the original individual object to clone.
 *  \return Pointer to the allocated individual.
 */
Object* IndividualAlloc::clone(const Object& inOrigObj) const
{
#if Beagle_NoDebug == 0
  Individual* lIndividual = new Individual(castObjectT<const Individual&>(inOrigObj));
  if(!lIndividual) throw Beagle_InternalExceptionM("Out of memory");
  return lIndividual;
#else // Beagle_NoDebug == 0
  return new Individual(castObjectT<const Individual&>(inOrigObj));
#endif // Beagle_NoDebug == 0
}


/*!
 *  \brief Copy an individual into another.
 *  \param outCopyObj Constant reference to the original individual to copy.
 *  \param inOrigObj  Reference to the individual that is a copy of the original.
 */
void IndividualAlloc::copy(Object& outCopyObj, const Object& inOrigObj) const
{
  Individual& lCopyIndividual = castObjectT<Individual&>(outCopyObj);
  const Individual& lOrigIndividual = castObjectT<const Individual&>(inOrigObj);
  lCopyIndividual = lOrigIndividual;
}


