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
 *  \file    beagle/src/Deme.cpp
 *  \brief   Source code of class Deme.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 21:09:20 $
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
 *  \brief Contruct a deme.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 */
Deme::Deme(Individual::Alloc::Handle inIndividualAlloc, unsigned int inN) :
   Individual::Bag(inIndividualAlloc,inN),
   mHallOfFame(inIndividualAlloc),
   mStats(new GenerationStats::Alloc(new MeasureStats::Alloc))
{ }


/*!
 *  \brief Contruct a deme.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 *  \param inModel Model to use to construct the deme,
 */
Deme::Deme(Individual::Alloc::Handle inIndividualAlloc,
           unsigned int inN,
           const Individual& inModel) :
   Individual::Bag(inIndividualAlloc,inN,inModel),
   mHallOfFame(inIndividualAlloc),
   mStats(new GenerationStats::Alloc(new MeasureStats::Alloc))
{ }


/*!
 *  \brief Read a deme from an input stream
 *  \param ioIS XML input stream to read the deme from
 *  \throw Beagle::IOException If the format is not respected.
 */
void Deme::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Deme"));

  ioIS.extractStartTag(std::string("Statistics"));
  ioIS >> mStats;
  ioIS.extractEndTag();

  ioIS.extractStartTag(std::string("HallOfFame"));
  std::string lSizeHOFStr;
  bool lSizeHOFPresent = ioIS.extractAttribute(std::string("size"), lSizeHOFStr);
  if(!lSizeHOFPresent) throw Beagle_IOExceptionM(ioIS,"Size of Hall-Of-Fame is not present!");
  unsigned int lSizeHOFUInt = str2uint(lSizeHOFStr);
  mHallOfFame.resize(lSizeHOFUInt);
  for(unsigned int j=0; j<mHallOfFame.size(); ++j) ioIS >> *mHallOfFame[j];
  ioIS.extractEndTag();

  ioIS.extractStartTag(std::string("Population"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of population attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  resize(lSizeUInt);
  for(unsigned int i=0; i<size(); ++i) ioIS >> *(*this)[i];
  ioIS.extractEndTag();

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
    if(inSizeHOF != mHallOfFame.size()) {
      mHallOfFame.resize(0);
      return true;
    }
    else return false;
  }

  if(mHallOfFame.size() > inSizeHOF) mHallOfFame.resize(inSizeHOF);

  bool lHOFModified = false;
  Individual::Bag lTempPop;
  lTempPop.insert(lTempPop.end(), begin(), end());
  std::make_heap(lTempPop.begin(), lTempPop.end(), IsLessPointerPredicate());

  if(mHallOfFame.size() < inSizeHOF) {
    while((lTempPop.empty() == false) && (mHallOfFame.size() < inSizeHOF)) {
      bool lIsIdentical = false;
      for(unsigned int i=0; i<mHallOfFame.size(); i++) {
        if(lTempPop[0]->isIdentical(*mHallOfFame[i]) == true) {
          lIsIdentical = true;
          break;
        }
      }
      if(lIsIdentical == false) {
        mHallOfFame.push_back(mHallOfFame.getTypeAlloc()->clone(*lTempPop[0]));
        lHOFModified = true;
      }
      std::pop_heap(lTempPop.begin(), lTempPop.end(), IsLessPointerPredicate());
      lTempPop.pop_back();
    }
  }
  else {
    std::make_heap(mHallOfFame.begin(), mHallOfFame.end(), IsMorePointerPredicate());

    while((lTempPop.empty() == false) && (mHallOfFame.front()->isLess(*lTempPop.front()))) {
      bool lIsIdentical = false;
      for(unsigned int i=0; i<mHallOfFame.size(); i++) {
        if(lTempPop[0]->isIdentical(*mHallOfFame[i])) {
          lIsIdentical = true;
          break;
        }
      }
      if(lIsIdentical == false) {
        std::pop_heap(mHallOfFame.begin(), mHallOfFame.end(), IsMorePointerPredicate());
        mHallOfFame.back() = mHallOfFame.getTypeAlloc()->clone(*lTempPop[0]);
        std::push_heap(mHallOfFame.begin(), mHallOfFame.end(), IsMorePointerPredicate());
        lHOFModified = true;
      }
      std::pop_heap(lTempPop.begin(), lTempPop.end(), IsLessPointerPredicate());
      lTempPop.pop_back();
    }
  }

  if(lHOFModified) std::sort(mHallOfFame.begin(), mHallOfFame.end(), IsMorePointerPredicate());
  return lHOFModified;
}


/*!
 *  \brief Add a generation statistical element to the deme stats.
 *  \param inNewGenerationStats Handle to the statistical measures to add.
 */
void Deme::updateStats(GenerationStats::Handle inNewGenerationStats)
{
  mStats.push_back(inNewGenerationStats);
}


/*!
 *  \brief Write the actual deme in a XML output stream.
 *  \param ioOS Output stream to write the deme into.
 *  \throw Beagle::IOException
 */
void Deme::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Deme"));

  ioOS.insertStartTag(std::string("Statistics"));
  ioOS << mStats;
  ioOS.insertEndTag();

  ioOS.insertStartTag(std::string("HallOfFame"));
  ioOS.insertAttribute(std::string("size"), uint2str(mHallOfFame.size()));
  for(unsigned int i=0; i<mHallOfFame.size(); ++i) ioOS << *mHallOfFame[i];
  ioOS.insertEndTag();

  ioOS.insertStartTag(std::string("Population"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  for(unsigned int j=0; j<size(); ++j) ioOS << *(*this)[j];
  ioOS.insertEndTag();

  ioOS.insertEndTag();
}



