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
 *  \file   beagle/src/Deme.cpp
 *  \brief  Source code of class Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2003/03/20 17:05:20 $
 */

#include <algorithm>

#include "beagle/Deme.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/IsLessPointerPredicate.hpp"
#include "beagle/IsMorePointerPredicate.hpp"
#include "beagle/Individual.hpp"
#include "beagle/Genotype.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/ObjectException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a deme.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 */
Deme::Deme(Individual::Alloc::Handle inIndividualAlloc, unsigned int inN) :
   Individual::Bag(inIndividualAlloc,inN),
   mHallOfFame(new Individual::Bag(inIndividualAlloc)),
   mStats(new PopulationStats(new GenerationStats::Alloc(new MeasureStats::Alloc)))
{ }


/*!
 *  \brief Construct a deme.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 *  \param inGenStatsAlloc Generations stats allocator.
 */
Deme::Deme(Individual::Alloc::Handle inIndividualAlloc, unsigned int inN,
           GenerationStats::Alloc::Handle inGenStatsAlloc) :
   Individual::Bag(inIndividualAlloc,inN),
   mHallOfFame(new Individual::Bag(inIndividualAlloc)),
   mStats(new PopulationStats(inGenStatsAlloc))
{ }


/*!
 *  \brief Copy construct a deme.
 *  \param inOriginalDeme Original deme to use as original of the actual deme.
 */
Deme::Deme(const Deme& inOriginalDeme) :
  mHallOfFame(new Individual::Bag(inOriginalDeme.mHallOfFame->getTypeAlloc())),
  mStats(new PopulationStats(new GenerationStats::Alloc(new MeasureStats::Alloc)))
{
  (*this) = inOriginalDeme;
}


/*!
 *  \brief Copy a deme.
 *  \param inOriginalDeme Original deme to use as original of the actual deme.
 */
Deme& Deme::operator=(const Deme& inOriginalDeme)
{
  if(this == &inOriginalDeme) return *this;
  Individual::Bag::operator=(inOriginalDeme);
  mHallOfFame->setTypeAlloc(inOriginalDeme.mHallOfFame->getTypeAlloc());
  mHallOfFame->copyData(*inOriginalDeme.mHallOfFame);
  mStats->setTypeAlloc(inOriginalDeme.mStats->getTypeAlloc()); 
  mStats->copyData(*inOriginalDeme.mStats);
  return *this;
}


/*!
 *  \brief Copy a deme and clone the individuals it haves.
 *  \param inOrigContainer Original deme to copy.
 *  \throw BadCastException If the deme received as argument have no type allocator.
 */
void Deme::copyData(const Container& inOrigContainer)
{
  const Deme& lOrigDeme = castObjectT<const Deme&>(inOrigContainer);
  if(lOrigDeme.getTypeAlloc() == NULL) {
    std::string lMessage = "The copyData() method must be call only with as argument a deme";
    lMessage += " that have a type allocator!";
    throw Beagle_InternalExceptionM(lMessage);
  }
  if(this == &lOrigDeme) return;
  (*this) = lOrigDeme;
  clear();
  for(unsigned int i=0; i<lOrigDeme.size(); ++i) {
    Beagle_NonNullPointerAssertM(lOrigDeme[i]);
    push_back(getTypeAlloc()->cloneData(*lOrigDeme[i]));
  }
}


/*!
 *  \brief Read a deme from an input stream
 *  \param ioIS XML input stream to read the deme from
 *  \throw Beagle::IOException If the format is not respected.
 */
void Deme::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Deme");
  readStats(ioIS);
  readHallOfFame(ioIS);
  readPopulation(ioIS);
  ioIS.extractEndTag();
}


/*!
 *  \brief Read a deme hall-of-fame from an input stream
 *  \param ioIS XML input stream to read the deme from
 *  \throw Beagle::IOException If the format is not respected.
 */
void Deme::readHallOfFame(InputStream& ioIS)
{
  ioIS.extractStartTag("HallOfFame");
  std::string lSizeHOFStr;
  bool lSizeHOFPresent = ioIS.extractAttribute("size", lSizeHOFStr);
  if(!lSizeHOFPresent) throw Beagle_IOExceptionM(ioIS,"Size of Hall-Of-Fame is not present!");
  unsigned int lSizeHOFUInt = str2uint(lSizeHOFStr);
  mHallOfFame->resize(lSizeHOFUInt);
  for(unsigned int j=0; j<mHallOfFame->size(); ++j) ioIS >> *(*mHallOfFame)[j];
  ioIS.extractEndTag();
}


/*!
 *  \brief Read a deme population from an input stream
 *  \param ioIS XML input stream to read the deme from
 *  \throw Beagle::IOException If the format is not respected.
 */
void Deme::readPopulation(InputStream& ioIS)
{
  ioIS.extractStartTag("Population");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of population attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  resize(lSizeUInt);
  for(unsigned int i=0; i<size(); ++i) ioIS >> *(*this)[i];
  ioIS.extractEndTag();
}


/*!
 *  \brief Read a deme statistics from an input stream
 *  \param ioIS XML input stream to read the deme from
 *  \throw Beagle::IOException If the format is not respected.
 */
void Deme::readStats(InputStream& ioIS)
{
  ioIS.extractStartTag("Statistics");
  ioIS >> *mStats;
  ioIS.extractEndTag();
}


/*!
 *  \brief Update the Hall-of-Fame with the actual deme's individuals, if necessary.
 *  \param inSizeHOF The desired size of the Hall-of-Fame.
 *  \return True if the HOF had been modified, false if not.
 */
bool Deme::updateHallOfFame(unsigned int inSizeHOF)
{
  if(inSizeHOF == 0) {
    if(inSizeHOF != mHallOfFame->size()) {
      mHallOfFame->resize(0);
      return true;
    }
    else return false;
  }

  if(mHallOfFame->size() > inSizeHOF) mHallOfFame->resize(inSizeHOF);

  bool lHOFModified = false;
  Individual::Bag lTempPop;
  lTempPop.insert(lTempPop.end(), begin(), end());
  std::make_heap(lTempPop.begin(), lTempPop.end(), IsLessPointerPredicate());

  if(mHallOfFame->size() < inSizeHOF) {
    while((lTempPop.empty() == false) && (mHallOfFame->size() < inSizeHOF)) {
      bool lIsIdentical = false;
      for(unsigned int i=0; i<mHallOfFame->size(); i++) {
        if(lTempPop[0]->isIdentical(*(*mHallOfFame)[i]) == true) {
          lIsIdentical = true;
          break;
        }
      }
      if(lIsIdentical == false) {
        mHallOfFame->push_back(mHallOfFame->getTypeAlloc()->cloneData(*lTempPop[0]));
        lHOFModified = true;
      }
      std::pop_heap(lTempPop.begin(), lTempPop.end(), IsLessPointerPredicate());
      lTempPop.pop_back();
    }
  }
  else {
    std::make_heap(mHallOfFame->begin(), mHallOfFame->end(), IsMorePointerPredicate());

    while((lTempPop.empty() == false) && (mHallOfFame->front()->isLess(*lTempPop.front()))) {
      bool lIsIdentical = false;
      for(unsigned int i=0; i<mHallOfFame->size(); i++) {
        if(lTempPop[0]->isIdentical(*(*mHallOfFame)[i])) {
          lIsIdentical = true;
          break;
        }
      }
      if(lIsIdentical == false) {
        std::pop_heap(mHallOfFame->begin(), mHallOfFame->end(), IsMorePointerPredicate());
        mHallOfFame->back() = mHallOfFame->getTypeAlloc()->cloneData(*lTempPop[0]);
        std::push_heap(mHallOfFame->begin(), mHallOfFame->end(), IsMorePointerPredicate());
        lHOFModified = true;
      }
      std::pop_heap(lTempPop.begin(), lTempPop.end(), IsLessPointerPredicate());
      lTempPop.pop_back();
    }
  }

  if(lHOFModified) std::sort(mHallOfFame->begin(), mHallOfFame->end(), IsMorePointerPredicate());
  return lHOFModified;
}


/*!
 *  \brief Check if an individual should be added to the hall-of-fame, and add it if necessary.
 *  \param inSizeHOF The desired size of the hall-of-fame.
 *  \param inIndividual Individual that is checked for addition to the hall-of-fame.
 *  \return True if the HOF had been modified, false if not.
 */
bool Deme::updateHOFWithIndividual(unsigned int inSizeHOF, const Individual& inIndividual)
{
  if(inSizeHOF == 0) {
    if(inSizeHOF != mHallOfFame->size()) {
      mHallOfFame->resize(0);
      return true;
    }
    else return false;
  }

  bool lIsBetter    = false;
  bool lIsIdentical = false;
  bool lHOFModified = false;
  for(unsigned int i=0; i<mHallOfFame->size(); i++) {
    if(inIndividual.isIdentical(*(*mHallOfFame)[i])) lIsIdentical = true;
    if((*mHallOfFame)[i]->isLess(inIndividual)) lIsBetter = true;
  } 
  if((lIsIdentical == false) && (lIsBetter || (mHallOfFame->size() < inSizeHOF))) {
    mHallOfFame->push_back(mHallOfFame->getTypeAlloc()->cloneData(inIndividual));
    lHOFModified = true;
  }
  if(mHallOfFame->size() > inSizeHOF) {
    std::sort(mHallOfFame->begin(), mHallOfFame->end(), IsMorePointerPredicate());
    mHallOfFame->resize(inSizeHOF);
    lHOFModified = true;
  } else if(lHOFModified) {
    std::sort(mHallOfFame->begin(), mHallOfFame->end(), IsMorePointerPredicate());
  }
  return lHOFModified; 
}


/*!
 *  \brief Add a generation statistical element to the deme stats.
 *  \param inNewGenerationStats Handle to the statistical measures to add.
 */
void Deme::updateStats(GenerationStats::Handle inNewGenerationStats)
{
  mStats->push_back(inNewGenerationStats);
}


/*!
 *  \brief Write the actual deme in a XML output stream.
 *  \param ioOS Output stream to write the deme into.
 *  \throw Beagle::IOException
 */
void Deme::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Deme");
  writeStats(ioOS);
  writeHallOfFame(ioOS);
  writePopulation(ioOS);
  ioOS.insertEndTag();
}

/*!
 *  \brief Write the actual deme hall-of-fame in a XML output stream.
 *  \param ioOS Output stream to write the deme into.
 *  \throw Beagle::IOException
 */
void Deme::writeHallOfFame(OutputStream& ioOS) const
{
  ioOS.insertStartTag("HallOfFame");
  ioOS.insertAttribute("size", uint2str(mHallOfFame->size()));
  for(unsigned int i=0; i<mHallOfFame->size(); ++i) ioOS << *(*mHallOfFame)[i];
  ioOS.insertEndTag();
}


/*!
 *  \brief Write the actual deme population in a XML output stream.
 *  \param ioOS Output stream to write the deme into.
 *  \throw Beagle::IOException
 */
void Deme::writePopulation(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Population");
  ioOS.insertAttribute("size", uint2str(size()));
  for(unsigned int j=0; j<size(); ++j) ioOS << *(*this)[j];
  ioOS.insertEndTag();
}


/*!
 *  \brief Write the actual deme statistics in a XML output stream.
 *  \param ioOS Output stream to write the deme into.
 *  \throw Beagle::IOException
 */
void Deme::writeStats(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Statistics");
  ioOS << *mStats;
  ioOS.insertEndTag();
}





