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
 *  \file   beagle/src/Vivarium.cpp
 *  \brief  Source code of class Vivarium.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.17 $
 *  $Date: 2003/04/27 00:16:42 $
 */

#include <algorithm>

#include "beagle/Vivarium.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Default constructor of vivarium prohibited!
 */
Vivarium::Vivarium()
{
  throw Beagle_ObjectExceptionM("Illegal call to the default constructor of Vivarium!");
}


/*!
 *  \brief Construct a vivarium.
 *  \param inStatsAlloc Generations stats allocator.
 *  \param inDemeAlloc Allocator of demes.
 *  \param inN Number of demes of the vivarium.
 */
Vivarium::Vivarium(Stats::Alloc::Handle inStatsAlloc,
                   Deme::Alloc::Handle inDemeAlloc,
                   unsigned int inN) :
  Deme::Bag(inDemeAlloc,inN),
  mStatsAlloc(inStatsAlloc),
  mStats(castObjectT<Stats*>(inStatsAlloc->allocate()))
{ }


/*!
 *  \brief Copy-construct a vivarium.
 *  \param inOrigVivarium Vivarium to copy.
 */
Vivarium::Vivarium(const Vivarium& inOrigVivarium)
{
  (*this) = inOrigVivarium;
}


/*!
 *  \brief Copy a vivarium.
 *  \param inOrigVivarium Vivarium to copy.
 */
Vivarium& Vivarium::operator=(const Vivarium& inOrigVivarium)
{
  if(this == &inOrigVivarium) return *this;
  Deme::Bag::operator=(inOrigVivarium);
  mStatsAlloc = inOrigVivarium.mStatsAlloc;
  mStats = castObjectT<Stats*>(mStatsAlloc->clone(*inOrigVivarium.mStats));
  return *this;
}


/*!
 *  \brief Copy a vivarium and clone the demes that it haves.
 *  \param inOrigContainer Original vivarium to copy.
 *  \throw BadCastException If the vivarium received as argument have no type allocator.
 */
void Vivarium::copyData(const Container& inOrigContainer)
{
  const Vivarium& lRightVivarium = castObjectT<const Vivarium&>(inOrigContainer);
  if(lRightVivarium.getTypeAlloc() == NULL) {
    std::string lMessage = "The copyData() method must be call only with as argument a vivarium";
    lMessage += " that have a type allocator!";
    throw Beagle_InternalExceptionM(lMessage);
  }
  if(this == &lRightVivarium) return;
  (*this) = lRightVivarium;
  clear();
  for(unsigned int i=0; i<lRightVivarium.size(); ++i) {
    Beagle_NonNullPointerAssertM(lRightVivarium[i]);
    push_back(getTypeAlloc()->cloneData(*lRightVivarium[i]));
  }
}


/*!
 *  \brief Read a vivarium from an input stream
 *  \param ioIS XML input stream to read the vivarium from.
 *  \throw Beagle::IOException If the format is not respected.
 */
void Vivarium::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Vivarium");
  readStats(ioIS);
  readPopulation(ioIS);
  ioIS.extractEndTag();
}


/*!
 *  \brief Read a vivarium statistics from an input stream
 *  \param ioIS XML input stream to read the vivarium statistics from.
 *  \throw Beagle::IOException If the format is not respected.
 */
void Vivarium::readStats(InputStream& ioIS)
{
  ioIS >> *mStats;
}


/*!
 *  \brief Read a vivarium population from an input stream
 *  \param ioIS XML input stream to read the vivarium population from.
 *  \throw Beagle::IOException If the format is not respected.
 */
void Vivarium::readPopulation(InputStream& ioIS)
{
  ioIS.extractStartTag("Population");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of vivarium attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  resize(lSizeUInt);
  for(unsigned int i=0; i<size(); ++i) ioIS >> *(*this)[i];
  ioIS.extractEndTag();
}


/*!
 *  \brief Write the actual vivarium in a XML output stream.
 *  \param ioOS Output stream to write the vivarium into.
 */
void Vivarium::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Vivarium");
  writeStats(ioOS);
  writePopulation(ioOS);
  ioOS.insertEndTag();
}


/*!
 *  \brief Write the vivarium population in a XML output stream.
 *  \param ioOS Output stream to write the vivarium population into.
 */
void Vivarium::writePopulation(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Population");
  ioOS.insertAttribute("size", uint2str(size()));
  for(unsigned int j=0; j<size(); ++j) ioOS << *(*this)[j];
  ioOS.insertEndTag();
}


/*!
 *  \brief Write the vivarium statistics in a XML output stream.
 *  \param ioOS Output stream to write the vivarium statistics into.
 */
void Vivarium::writeStats(OutputStream& ioOS) const
{
  ioOS << *mStats;
}
