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
 *  \file    beagle/src/Map.cpp
 *  \brief   Source code of class Map.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 21:09:21 $
 */

#include <algorithm>

#include "beagle/Map.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/IsEqualMapPairPredicate.hpp"
#include "beagle/IsLessMapPairPredicate.hpp"
#include "beagle/IOException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Compare equality of two maps.
 *  \param inRightObj Map to compare to this.
 *  \return True if maps are equals, false if not.
 *  \throw Beagle::BadCastException If compared maps Objects are not of the same type.
 *
 *  Returns true if the range [ 0, min(end(),inRightObj.end()) )
 *  are identical when compared element-by-element, and otherwise returns false.
 */
bool Map::isEqual(const Object& inRightObj) const
{
  const Map& lRightMap = castObjectT<const Map&>(inRightObj);
  Map::const_iterator lFirstIter1 = begin();
  unsigned int lSizeCompared = ( (size()<lRightMap.size()) ? size() : lRightMap.size() );
  Map::const_iterator lLastIter1 = begin();
  for(unsigned int i=0; i<lSizeCompared; ++i) ++lLastIter1;
  Map::const_iterator lFirstIter2 = lRightMap.begin();
  return std::equal(lFirstIter1, lLastIter1, lFirstIter2, IsEqualMapPairPredicate());
}


/*!
 *  \brief Evaluate lexicographical order of two maps.
 *  \param inRightObj Map to compare to this.
 *  \return True if left map is less that the right one, false if not.
 *  \throw Beagle::BadCastException If compared map Objects are not of the same type.
 *
 *  Returns true if the actual object is lexicographically less than the right object
 *  in the range [ 0, min(end(),inRightObj.end()) ) when compared element-by-element,
 *  and otherwise returns false.
 */
bool Map::isLess(const Object& inRightObj) const
{
  const Map& lRightMap = castObjectT<const Map&>(inRightObj);
  Map::const_iterator lFirstIter1 = begin();
  unsigned int lSizeCompared = ( (size()<lRightMap.size()) ? size() : lRightMap.size() );
  Map::const_iterator lLastIter1 = begin();
  for(unsigned int i=0; i<lSizeCompared; ++i) ++lLastIter1;
  Map::const_iterator lFirstIter2 = lRightMap.begin();
  Map::const_iterator lLastIter2  = lRightMap.begin();
  for(unsigned int i=0; i<lSizeCompared; ++i) ++lLastIter2;
  return std::lexicographical_compare(lFirstIter1,
                                      lLastIter1,
                                      lFirstIter2,
                                      lLastIter2,
                                      IsLessMapPairPredicate());
}


/*!
 *  \brief Read a map from a Beagle input stream.
 *  \param ioIS Input stream to read the Map from.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void Map::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Map"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of map attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);

  for(size_type i=0; i<lSizeUInt; ++i) {
    std::string lEntryKey;
    ioIS.extractStartTag(std::string("Entry"));
    bool lKeyPresent = ioIS.extractAttribute(std::string("key"), lEntryKey);
    if(lKeyPresent == false) throw Beagle_IOExceptionM(ioIS, "No key given for actual entry!");
    if(find(lEntryKey) == end())
      throw Beagle_IOExceptionM(ioIS,std::string("Entry \"") + lEntryKey +
                                     std::string("\" doesn't exist in current map!"));
    (*this)[lEntryKey]->read(ioIS);
    ioIS.extractEndTag();
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Write a map into a Beagle output stream.
 *  \param ioOS Output stream to read the Map to.
 *  \throw Beagle::IOException If writing into the stream problems occured.
 */
void Map::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Map"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));

  for(const_iterator lIter = begin(); lIter != end(); ++lIter) {
    ioOS.insertStartTag(std::string("Entry"));
    ioOS.insertAttribute(std::string("key"), lIter->first);
    lIter->second->write(ioOS);
    ioOS.insertEndTag();
  }
  ioOS.insertEndTag();
}

