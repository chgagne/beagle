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
 *  \file    Bag.cpp
 *  \brief   Source code of class Bag.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 20, 2001
 *
 *  $Id: Bag.cpp,v 1.5 2002/03/18 19:54:53 cgagne Exp cgagne $
 */

#include <algorithm>
#include "beagle/object_cast.hpp"
#include "beagle/IsEqualPointerPredicate.hpp"
#include "beagle/IsLessPointerPredicate.hpp"
#include "beagle/IOException.hpp"
#include "beagle/Bag.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif // Beagle_UseRTTI == 1

using namespace Beagle;


/*!
 *  \brief Construct a bag of the size given, with a given smart pointers.
 *  \param inN Initial size of the bag.
 *  \param inPtr Pointer to use to initialize the bag.
 */
Bag::Bag(unsigned int inN, const Object::Handle& inPtr) :
  std::vector<Pointer>(inN, inPtr)
{ }

/*!
 *  \brief Compare equality of two bags.
 *  \param inRightObj Bag to compare to this.
 *  \return True if bags are equals, false if not.
 *  \throw Beagle::BadCastException If compared bag Objects are not of the same type.
 *
 *  Returns true if the range [ 0, min(end(),inRightObj.end()) )
 *  are identical when compared element-by-element, and otherwise returns false.
 */
bool Bag::isEqual(const Object& inRightObj) const
{
  const Bag& lRightBag = object_cast<const Bag&>(inRightObj);
  Bag::const_iterator lFirstIter1 = begin();
  unsigned int lSizeCompared = ( (size()<lRightBag.size()) ? size() : lRightBag.size() );
  Bag::const_iterator lLastIter1  = begin() + lSizeCompared;
  Bag::const_iterator lFirstIter2 = lRightBag.begin();
  return std::equal(lFirstIter1, lLastIter1, lFirstIter2, IsEqualPointerPredicate());
}


/*!
 *  \brief Evaluate lexicographical order of two bags.
 *  \param inRightObj Bag to compare to this.
 *  \return True if left bag is less that the right one, false if not.
 *  \throw Beagle::BadCastException If compared bag Objects are not of the same type.
 *
 *  Returns true if the actual object is lexicographically less than the right object
 *  in the range [ 0, min(end(),inRightObj.end()) ) when compared element-by-element,
 *  and otherwise returns false.
 */
bool Bag::isLess(const Object& inRightObj) const
{
  const Bag& lRightBag = object_cast<const Bag&>(inRightObj);
  Bag::const_iterator lFirstIter1 = begin();
  unsigned int lSizeCompared = ( (size()<lRightBag.size()) ? size() : lRightBag.size() );
  Bag::const_iterator lLastIter1  = begin() + lSizeCompared;
  Bag::const_iterator lFirstIter2 = lRightBag.begin();
  Bag::const_iterator lLastIter2  = lRightBag.begin() + lSizeCompared;
  return std::lexicographical_compare(lFirstIter1,
                                      lLastIter1,
                                      lFirstIter2,
                                      lLastIter2,
                                      IsLessPointerPredicate());
}


/*!
 *  \brief Read a bag from a Beagle input stream.
 *  \param ioIS Input stream to read the Bag from.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void Bag::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Bag"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of bag attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  if(lSizeUInt > size())
    throw Beagle_IOExceptionM(ioIS,
                              std::string("Attribute size (") +
                              lSizeStr +
                              std::string(") is bigger than the actual size of bag (") +
                              uint2str(size()) +
                              std::string(")!")
                              );
  resize(lSizeUInt);
  std::string lBagType;
  bool lTypePresent = ioIS.extractAttribute(std::string("type"), lBagType);
  if(!lTypePresent) throw Beagle_IOExceptionM(ioIS,"Bag type attribute is not present!");
  if(lBagType != std::string("mixed"))
    throw Beagle_IOExceptionM(ioIS,"Bag type attribute is not mixed (but it should)!");
  for(size_type i=0; i<size(); ++i) {
    if(!(*this)[i]) {
      ioIS.extractStartTag(std::string("NullHandle"));
      ioIS.extractEndTag();
    } else ioIS >> *(*this)[i];
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Write a bag into a Beagle output stream.
 *  \param ioOS Output stream to read the Bag to.
 *  \throw Beagle::IOException If writing into the stream problems occured.
 */
void Bag::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Bag"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  ioOS.insertAttribute(std::string("type"), std::string("mixed"));
//#if Beagle_UseRTTI == 1
//  ioOS.insertAttribute(std::string("id"), std::string(typeid(*this).name()));
//#endif // Beagle_UseRTTI == 1
  for(size_type i=0; i<size(); ++i) {
    if(!(*this)[i]) {
      ioOS.insertStartTag(std::string("NullHandle"));
      ioOS.insertEndTag();
    } else ioOS << *(*this)[i];
  }
  ioOS.insertEndTag();
}

