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
 *  \file   beagle/src/GenerationStats.cpp
 *  \brief  Source code of class GenerationStats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2003/03/19 21:21:53 $
 */

#include <algorithm>

#include "beagle/castObjectT.hpp"
#include "beagle/IOException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/GenerationStats.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new generation stats.
 *  \param inTypeAlloc Type allocator of measure stats.
 *  \param inN Size of the generation stats.
 */
GenerationStats::GenerationStats(MeasureStats::Alloc::Handle inTypeAlloc, unsigned int inN) :
  MeasureStats::Bag(inTypeAlloc, inN)
{ }


/*!
 *  \brief Construct a new generation stats.
 *  \param inTypeAlloc Type allocator of measure stats.
 *  \param inN Size of the generation stats.
 *  \param inModel Model to use to build the measure stats.
 */
GenerationStats::GenerationStats(MeasureStats::Alloc::Handle inTypeAlloc, unsigned int inN,
                                 const MeasureStats& inModel) :
  MeasureStats::Bag(inTypeAlloc, inN, inModel)
{ }


/*!
 *  \brief Copy a generation stats with its data (hard copy).
 *  \param inOrigContainer Original generation stats to copy.
 */
void GenerationStats::copyData(const Container& inOrigContainer)
{
  const GenerationStats& lOrigGenStats = castObjectT<const GenerationStats&>(inOrigContainer);
  if(lOrigGenStats.getTypeAlloc() == NULL) {
    std::string lMessage = "The copyData() method must be call only with as argument a generation";
    lMessage += " stats that have a type allocator!";
    throw Beagle_InternalExceptionM(lMessage);
  }
  if(this == &lOrigGenStats) return;
  (*this) = lOrigGenStats;
  clear();
  for(unsigned int i=0; i<lOrigGenStats.size(); ++i) {
    Beagle_NonNullPointerAssertM(lOrigGenStats[i]);
    push_back(getTypeAlloc()->clone(*lOrigGenStats[i]));
  }
}


/*!
 *  \brief Read a generation stats from a Beagle XML stream.
 *  \param ioIS Input stream to read the generation stats from.
 */
void GenerationStats::read(InputStream& ioIS)
{
  ioIS.extractStartTag("GenerationStats");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of Container attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  if((getTypeAlloc() == NULL) && (lSizeUInt > size())) {
    std::string lMessage = "Attribute size (";
    lMessage += lSizeStr;
    lMessage += ") is bigger than the actual size (";
    lMessage +=  uint2str(size());
    lMessage += "), and there is no type allocator to resize the generation stats!";
    throw Beagle_IOExceptionM(ioIS, lMessage);
  }
  resize(lSizeUInt);
  for(size_type i=0; i<size(); ++i) {
    if(!(*this)[i]) {
      ioIS.extractStartTag("NullHandle");
      ioIS.extractEndTag();
    }
    else ioIS >> *(*this)[i];
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Write a generation stats into a Beagle XML stream.
 *  \param ioOS Output stream to write the generation stats into.
 */
void GenerationStats::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("GenerationStats");
  ioOS.insertAttribute("size", uint2str(size()));
  for(size_type i=0; i<size(); ++i) {
    if(!(*this)[i]) {
      ioOS.insertStartTag("NullHandle");
      ioOS.insertEndTag();
    }
    else ioOS << *(*this)[i];
  }
  ioOS.insertEndTag();
}

