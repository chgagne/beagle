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
 *  \file   beagle/src/Individual.cpp
 *  \brief  Source code of class Individual.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.17 $
 *  $Date: 2003/04/27 00:16:41 $
 */

#include "beagle/Individual.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/BadCastException.hpp"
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
 *  \brief Contsruct an individual.
 *  \param inFitnessAlloc Fitness object allocator.
 *  \param inGenotypeAlloc Allocator of genotypes.
 *  \param inN Number of genotypes of the individual.
 */
Individual::Individual(Fitness::Alloc::Handle  inFitnessAlloc,
                       Genotype::Alloc::Handle inGenotypeAlloc,
                       unsigned int inN) :
  Genotype::Bag(inGenotypeAlloc,inN),
  mFitnessAlloc(inFitnessAlloc),
  mFitness(castObjectT<Fitness*>(inFitnessAlloc->allocate()))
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
 *  \param inRightIndividual Original individual to copy.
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
 *  \brief Copy an individual and its data (genotype and fitness)
 *  \param inOrigContainer Original individual to copy.
 *  \throw BasCastException If the types of the original individual are not as specified.
 */
void Individual::copyData(const Container& inOrigContainer)
{
  const Individual& lOrigIndividual = castObjectT<const Individual&>(inOrigContainer);
  if(lOrigIndividual.getTypeAlloc() == NULL) {
    std::string lMessage = "The copyData() method must be call only with as argument a individual";
    lMessage += " that have a type allocator!";
    throw Beagle_InternalExceptionM(lMessage);
  }
  if(this == &lOrigIndividual) return;
  (*this) = lOrigIndividual;
  clear();
  for(unsigned int i=0; i<lOrigIndividual.size(); ++i) {
    Beagle_NonNullPointerAssertM(lOrigIndividual[i]);
    push_back(getTypeAlloc()->clone(*lOrigIndividual[i]));
  }
}


/*!
 *  \brief  Compare the fitness of two individual.
 *  \param  inRightObj Individual to compare to this.
 *  \return True if individuals have the same fitness, false if not.
 *  \throw  AssertException When a fitness handle of the individuals is NULL.
 *  \throw  BadCastException If the types of the parameters are not as specified.
 */
bool Individual::isEqual(const Object& inRightObj) const
{
  const Individual& lRightIndividual = castObjectT<const Individual&>(inRightObj);
  if((mFitness == NULL) && (lRightIndividual.mFitness == NULL)) return true;
  if((mFitness == NULL) || (lRightIndividual.mFitness == NULL)) return false;
  return mFitness->isEqual(*lRightIndividual.mFitness);
}


/*!
 *  \brief  Compare the equality of the genotypes of two individuals.
 *  \param  inRightIndividual Individual to compare to this.
 *  \return True if individuals are identicals, false if not.
 */
bool Individual::isIdentical(const Individual& inRightIndividual) const
{
  if(size() != inRightIndividual.size()) return false;
  for(unsigned int i=0; i<size(); ++i) {
    if((*this)[i]->isEqual(*inRightIndividual[i]) == false) return false;
  }
  return true;
}


/*!
 *  \brief  Compare the fitness order of two individuals.
 *  \param  inRightObj Individual to compare to this.
 *  \return True if left individual fitness is less that the right one, false if not.
 *  \throw  AssertException When a fitness handle of the individuals is NULL.
 *  \throw  BadCastException If the types of the parameters are not as specified.
 */
bool Individual::isLess(const Object& inRightObj) const
{
  const Individual& lRightIndividual = castObjectT<const Individual&>(inRightObj);
  if((mFitness == NULL) || (lRightIndividual.mFitness == NULL)) return false;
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
  ioIS.extractStartTag("Individual");
  std::string lSizeGenoString;
  bool lSizeGenoPresent = ioIS.extractAttribute("size", lSizeGenoString);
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
  ioOS.insertStartTag("Individual");
  ioOS.insertAttribute("size", uint2str(size()));
  if(mFitness!=NULL) mFitness->write(ioOS);
  else {
    ioOS.insertStartTag("Fitness");
    ioOS.insertEndTag();   
  }
  for(unsigned int i=0; i<size(); ++i) {
    (*this)[i]->write(ioOS);
  }
  ioOS.insertEndTag();
}

