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
 *  \file    beagle/src/Individual.cpp
 *  \brief   Source code of class Individual.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 21:09:20 $
 */

#include "beagle/Individual.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/IOException.hpp"
#include "beagle/ObjectException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/Fitness.hpp"

using namespace Beagle;


/*!
 *  \brief Default constructor of individual prohibited!
 */
Individual::Individual()
{
  throw Beagle_ObjectExceptionM("Illegal call to the default constructor of Individual!");
}


/*!
 *  \brief Contruct an individual.
 *  \param inFitnessAlloc Fitness object allocator.
  *  \param inGenotypeAlloc Allocator of genotypes.
 *  \param inN Number of genotypes of the individual.
 *  \param inModel Genotype to use as model to the individual ones.
 */
Individual::Individual(Fitness::Alloc::Handle  inFitnessAlloc,
                       Genotype::Alloc::Handle inGenotypeAlloc,
                       unsigned int inN) :
  Genotype::Bag(inGenotypeAlloc,inN),
  mFitnessAlloc(inFitnessAlloc)
{ }


/*!
 *  \brief Contruct an individual.
 *  \param inFitnessAlloc Fitness object allocator.
 *  \param inGenotypeAlloc Allocator of genotypes.
 *  \param inN Number of genotypes of the individual.
 *  \param inModel Genotype to use as model to the individual ones.
 */
Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc,
                       Genotype::Alloc::Handle inGenotypeAlloc,
                       unsigned int inN,
                       const Genotype& inModel) :
  Genotype::Bag(inGenotypeAlloc,inN,inModel),
  mFitnessAlloc(inFitnessAlloc)
{ }


/*!
 *  \brief Copy construct an individual.
 *  \param inRightIndividual Original individual to use.
 */
Individual::Individual(const Individual& inRightIndividual) :
  Genotype::Bag(inRightIndividual),
  mFitnessAlloc(inRightIndividual.mFitnessAlloc),
  mFitness(castObjectT<Fitness*>(
    inRightIndividual.mFitnessAlloc->clone(*inRightIndividual.mFitness)))
{ }


/*!
 *  \brief Copy an individual.
 *  \param inRightIndividual Original individual to use.
 *  \return Actual individual.
 */
Individual& Individual::operator=(const Individual& inRightIndividual)
{
  if(&inRightIndividual == this) return *this;
  Genotype::Bag::operator=(inRightIndividual);
  mFitnessAlloc = inRightIndividual.mFitnessAlloc;
  mFitness = castObjectT<Fitness*>(mFitnessAlloc->clone(*inRightIndividual.mFitness));
  return *this;
}


/*!
 *  \brief Compare the fitness of two individual.
 *  \param inRightObj Individual to compare to this.
 *  \return True if individuals have the same fitness, false if not.
 */
bool Individual::isEqual(const Object& inRightObj) const
{
  const Individual& lRightIndividual = castObjectT<const Individual&>(inRightObj);
  Beagle_NonNullPointerAssertM(mFitness);
  Beagle_NonNullPointerAssertM(lRightIndividual.mFitness);
  return mFitness->isEqual(*lRightIndividual.mFitness);
}


/*!
 *  \brief Compare the equality of the genotypes of two individuals.
 *  \param inRightIndiv Individual to compare to this.
 *  \return True if individuals are identicals, false if not.
 */
bool Individual::isIdentical(const Individual& inRightIndiv) const
{
  Beagle_AssertM(size() == inRightIndiv.size());
  for(unsigned int i=0; i<size(); ++i) {
    if((*this)[i]->isEqual(*inRightIndiv[i]) == false) return false;
  }
  return true;
}


/*!
 *  \brief Compare the fitness order of two individuals.
 *  \param inRightObj Individual to compare to this.
 *  \return True if left individual fitness is less that the right one, false if not.
 */
bool Individual::isLess(const Object& inRightObj) const
{
  const Individual& lRightIndividual = castObjectT<const Individual&>(inRightObj);
  Beagle_NonNullPointerAssertM(mFitness);
  Beagle_NonNullPointerAssertM(lRightIndividual.mFitness);
  return mFitness->isLess(*lRightIndividual.mFitness);
}


/*!
 *  \brief Read an individual from a Beagle input stream.
 *  \param ioIS Input stream to read the individual from.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void Individual::read(InputStream& ioIS)
{
  mFitness = castObjectT<Fitness*>(mFitnessAlloc->allocate());
  ioIS.extractStartTag(std::string("Individual"));
  std::string lSizeGenoString;
  bool lSizeGenoPresent = ioIS.extractAttribute(std::string("size"), lSizeGenoString);
  if(!lSizeGenoPresent) throw Beagle_IOExceptionM(ioIS,"Number of genotypes not specified!");
  unsigned int lSizeGenoUInt = str2uint(lSizeGenoString);
  resize(lSizeGenoUInt);
  mFitness->read(ioIS);
  for(unsigned int i=0; i<lSizeGenoUInt; ++i) (*this)[i]->read(ioIS);
  ioIS.extractEndTag();
}


/*!
 *  \brief Write an individual into a Beagle output stream.
 *  \param ioOS Output stream to write the individual into.
 *  \throw Beagle::IOException If writing into the stream problems occured.
 */
void Individual::write(OutputStream& ioOS) const
{
  if(!mFitness) throw Beagle_IOExceptionM(ioOS,"Fitness handle is not instanciated!");
  ioOS.insertStartTag(std::string("Individual"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  mFitness->write(ioOS);
  for(unsigned int i=0; i<size(); ++i) {
    (*this)[i]->write(ioOS);
  }
  ioOS.insertEndTag();
}

