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
 *  \file   beagle/src/Container.cpp
 *  \brief  Source code of class Container.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.16 $
 *  $Date: 2003/04/12 23:37:06 $
 */

#include <algorithm>
#include "beagle/castObjectT.hpp"
#include "beagle/IsEqualPointerPredicate.hpp"
#include "beagle/IsLessPointerPredicate.hpp"
#include "beagle/IOException.hpp"
#include "beagle/Container.hpp"

using namespace Beagle;


/*!
 *  \brief Default constructor.
 *  \param inTypeAlloc Allocator for elements.
 *  \param inN Initial number of elements.
 */
Container::Container(Object::Alloc::Handle inTypeAlloc, unsigned int inN) :
  std::vector<Object::Handle>(inN),
  mTypeAlloc(inTypeAlloc)
{
  if(mTypeAlloc != NULL) {
    for(unsigned int i=0; i<inN; i++) (*this)[i] = mTypeAlloc->allocate();
  }
}


/*!
 *  \brief Constructor with cloning initializer.
 *  \param inTypeAlloc Allocator for elements.
 *  \param inN Initial number of elements.
 *  \param inModel Cloning object.
 *  \par Note:
 *    Container elements are initialized with a clone of object inModel.
 */
Container::Container(Object::Alloc::Handle inTypeAlloc, unsigned int inN, const Object& inModel) :
  std::vector<Object::Handle>(inN),
  mTypeAlloc(inTypeAlloc)
{
  if(mTypeAlloc != NULL) {
    for(unsigned int i=0; i<inN; i++) (*this)[i] = mTypeAlloc->clone(inModel);
  }
}


/*!
 *  \brief Copy a container and clone the values that it haves.
 *  \param inOriginalContainer Original container to copy.
 *  \throw BadCastException If the deme received as argument have no type allocator.
 */
void Container::copyData(const Container& inOriginalContainer)
{
  if(inOriginalContainer.mTypeAlloc == NULL) {
    std::string lMessage = "The copyData() method must be call only with as argument a container";
    lMessage += " that have a type allocator!";
    throw Beagle_InternalExceptionM(lMessage);
  }
  if(this == &inOriginalContainer) return;
  (*this) = inOriginalContainer;
  clear();
  for(unsigned int i=0; i<inOriginalContainer.size(); ++i) {
    Beagle_NonNullPointerAssertM(inOriginalContainer[i]);
    push_back(mTypeAlloc->clone(*inOriginalContainer[i]));
  }
}


/*!
 *  \brief Compare equality of two containers.
 *  \param inRightObj Container to compare with *this.
 *  \return True if containers are equals, false otherwise.
 *  \throw BadCastException If compared containers are not of the same type.
 *  \par Note:
 *    Returns false if the container does not have the same size, returns true if the
 *    range [ 0, size()) are identical when compared element-by-element, and otherwise returns false.
 */
bool Container::isEqual(const Object& inRightObj) const
{
  const Container& lRightContainer = castObjectT<const Container&>(inRightObj);
  if(size() != lRightContainer.size()) return false;
  Container::const_iterator lFirstIter1 = begin();
  Container::const_iterator lLastIter1  = begin() + size();
  Container::const_iterator lFirstIter2 = lRightContainer.begin();
  return std::equal(lFirstIter1, lLastIter1, lFirstIter2, IsEqualPointerPredicate());
}


/*!
 *  \brief Evaluate lexicographical order of two containers.
 *  \param inRightObj Container to compare with *this.
 *  \return True if left container is less that the right one, false otherwise.
 *  \throw BadCastException If compared containers are not of the same type.
 *  \par Note:
 *    Returns true if the actual object is lexicographically less than the right object
 *    in the range [ 0, min(end(),inRightObj.end()) ) when compared element-by-element,
 *    and otherwise returns false.
 */
bool Container::isLess(const Object& inRightObj) const
{
  const Container& lRightContainer = castObjectT<const Container&>(inRightObj);
  unsigned int lSizeCompared = minOf<unsigned int>(size(), lRightContainer.size());
  Container::const_iterator lFirstIter1 = begin();
  Container::const_iterator lLastIter1  = begin() + lSizeCompared;
  Container::const_iterator lFirstIter2 = lRightContainer.begin();
  Container::const_iterator lLastIter2  = lRightContainer.begin() + lSizeCompared;
  return std::lexicographical_compare(lFirstIter1,
                                      lLastIter1,
                                      lFirstIter2,
                                      lLastIter2,
                                      IsLessPointerPredicate());
}


/*!
 *  \brief Read container from Beagle input stream.
 *  \param ioIS Beagle input stream.
 *  \throw Beagle::IOException If any read error occur.
 */
void Container::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Bag");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of Container attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  if((!mTypeAlloc) && (lSizeUInt > size())) {
    std::string lMessage = "Attribute size (";
    lMessage += lSizeStr;
    lMessage += ") is bigger than the actual size (";
    lMessage +=  uint2str(size());
    lMessage += "), and there is no type allocator to resize the container!";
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
 *  \brief Resize container and, if necessary, allocate new elements.
 *  \param inN New number of elements.
 */
void Container::resize(unsigned int inN)
{
  unsigned int lActualSize = size();
  std::vector<Object::Handle>::resize(inN);
  if(mTypeAlloc != NULL && inN > lActualSize)  {
    for(size_type i=lActualSize; i<inN; ++i) (*this)[i] = mTypeAlloc->allocate();
  }
}

/*!
 *  \brief Resize container and, if necessary, allocate new elements using object clones.
 *  \param inN New number of elements.
 *  \param inModel cloning object.
 */
void Container::resize(unsigned int inN, const Object& inModel)
{
  unsigned int lActualSize = size();
  std::vector<Object::Handle>::resize(inN);
  if(mTypeAlloc != NULL && inN > lActualSize)  {
    for(size_type i=lActualSize; i<inN; ++i) (*this)[i] = mTypeAlloc->clone(inModel);
  }
}

/*!
 *  \brief Write Container into Beagle output stream.
 *  \param ioOS Beagle output stream.
 *  \throw Beagle::IOException If writing into the stream problems occured.
 */
void Container::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Bag");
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

