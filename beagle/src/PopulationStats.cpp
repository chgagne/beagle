/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/src/PopulationStats.cpp
 *  \brief  Source code of class PopulationStats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/07/18 02:52:30 $
 */

#include <algorithm>

#include "beagle/castObjectT.hpp"
#include "beagle/IOException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/PopulationStats.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new population stats.
 *  \param inTypeAlloc Type allocator of generation stats.
 *  \param inN Size of the population stats.
 */
PopulationStats::PopulationStats(GenerationStats::Alloc::Handle inTypeAlloc, unsigned int inN) :
  GenerationStats::Bag(inTypeAlloc, inN)
{ }


/*!
 *  \brief Construct a new population stats.
 *  \param inTypeAlloc Type allocator of population stats.
 *  \param inN Size of the population stats.
 *  \param inModel Model to use to build the generation stats.
 */
PopulationStats::PopulationStats(GenerationStats::Alloc::Handle inTypeAlloc, unsigned int inN,
                                 const GenerationStats& inModel) :
  GenerationStats::Bag(inTypeAlloc, inN, inModel)
{ }


/*!
 *  \brief Copy a population stats with its data (hard copy).
 *  \param inOrigContainer Original population stats to copy.
 */
void PopulationStats::copyData(const Container& inOrigContainer)
{
  const PopulationStats& lOrigPopStats = castObjectT<const PopulationStats&>(inOrigContainer);
  if(lOrigPopStats.getTypeAlloc() == NULL) {
    std::string lMessage = "The copyData() method must be call only with as argument a population";
    lMessage += " stats that have a type allocator!";
    throw Beagle_InternalExceptionM(lMessage);
  }
  if(this == &lOrigPopStats) return;
  (*this) = lOrigPopStats;
  clear();
  for(unsigned int i=0; i<lOrigPopStats.size(); ++i) {
    Beagle_NonNullPointerAssertM(lOrigPopStats[i]);
    push_back(getTypeAlloc()->clone(*lOrigPopStats[i]));
  }
}


/*!
 *  \brief Read a population stats from a Beagle XML stream.
 *  \param ioIS Input stream to read the population stats from.
 */
void PopulationStats::read(InputStream& ioIS)
{
  ioIS.extractStartTag("PopulationStats");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of Container attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  if((getTypeAlloc() == NULL) && (lSizeUInt > size())) {
    std::string lMessage = "Attribute size (";
    lMessage += lSizeStr;
    lMessage += ") is bigger than the actual size (";
    lMessage += uint2str(size());
    lMessage += "), and there is no type allocator to resize the generation stats!";
    throw Beagle_IOExceptionM(ioIS,lMessage);
  }
  resize(lSizeUInt);
  for(size_type i=0; i<size(); ++i) {
    if((*this)[i] == NULL) {
      ioIS.extractStartTag("NullHandle");
      ioIS.extractEndTag();
    }
    else ioIS >> *(*this)[i];
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Write a population stats into a Beagle XML stream.
 *  \param ioOS Output stream to write the population stats into.
 */
void PopulationStats::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("PopulationStats");
  ioOS.insertAttribute("size", uint2str(size()));
  for(size_type i=0; i<size(); ++i) {
    if((*this)[i] == NULL) {
      ioOS.insertStartTag("NullHandle");
      ioOS.insertEndTag();
    }
    else ioOS << *(*this)[i];
  }
  ioOS.insertEndTag();
}

