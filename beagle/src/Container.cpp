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
 *  \file    beagle/src/Container.cpp
 *  \brief   Source code of class Container.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 21:09:19 $
 */

#include <algorithm>
#include "beagle/castObjectT.hpp"
#include "beagle/IsEqualPointerPredicate.hpp"
#include "beagle/IsLessPointerPredicate.hpp"
#include "beagle/IOException.hpp"
#include "beagle/Container.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a container.
 *  \param inTypeAlloc Allocator use to fill the container.
 *  \param inN Initial size of the container.
 */
Container::Container(Object::Alloc::Handle inTypeAlloc,
                     unsigned int inN) :
  std::vector<Object::Handle>(inN),
  mTypeAlloc(inTypeAlloc)
{
  if(mTypeAlloc != NULL) {
    for(unsigned int i=0; i<inN; i++) (*this)[i] = mTypeAlloc->allocate();
  }
}


/*!
 *  \brief Construct a container.
 *  \param inTypeAlloc Allocator use to fill the container.
 *  \param inN Initial size of the container.
 *  \param inModel Model of object to use to allocate the new value of the container.
 */
Container::Container(Object::Alloc::Handle inTypeAlloc,
                     unsigned int inN, const Object& inModel) :
  std::vector<Object::Handle>(inN),
  mTypeAlloc(inTypeAlloc)
{
  if(mTypeAlloc != NULL) {
    for(unsigned int i=0; i<inN; i++) (*this)[i] = mTypeAlloc->clone(inModel);
  }
}


/*!
 *  \brief Copy contruct a container from another.
 *  \param inOriginal Original container to copy.
 */
Container::Container(const Container& inOriginal)
{
  Container::operator=(inOriginal);
}


/*!
 *  \brief Make a copy of a given container into the actual.
 *  \param inOriginal Original container to copy.
 */
Container& Container::operator=(const Container& inOriginal)
{
  if(&inOriginal == this) return *this;
  mTypeAlloc = inOriginal.mTypeAlloc;
  if(!mTypeAlloc) std::vector<Object::Handle>::operator=(inOriginal);
  else {
    resize(0);
    for(unsigned int i=0; i<inOriginal.size(); i++) {
      push_back(mTypeAlloc->clone(*(inOriginal[i])));
    }
  }
  return *this;
}


/*!
 *  Returns true if the range [ 0, min(end(),inRightObj.end()) )
 *  are identical when compared element-by-element, and otherwise returns false.
 *
 *  \brief Compare equality of two containers.
 *  \param inRightObj container to compare to this.
 *  \return True if containers are equals, false if not.
 *  \throw BadCastException If compared container Objects are not of the same type.
 */
bool Container::isEqual(const Object& inRightObj) const
{
  const Container& lRightContainer = castObjectT<const Container&>(inRightObj);
  unsigned int lSizeCompared = Beagle_MinM(size(), lRightContainer.size());
  Container::const_iterator lFirstIter1 = begin();
  Container::const_iterator lLastIter1  = begin() + lSizeCompared;
  Container::const_iterator lFirstIter2 = lRightContainer.begin();
  return std::equal(lFirstIter1, lLastIter1, lFirstIter2, IsEqualPointerPredicate());
}


/*!
 *  Returns true if the actual object is lexicographically less than the right object
 *  in the range [ 0, min(end(),inRightObj.end()) ) when compared element-by-element,
 *  and otherwise returns false.
 *
 *  \brief Evaluate lexicographical order of two containers.
 *  \param inRightObj Container to compare to this.
 *  \return True if left container is less that the right one, false if not.
 *  \throw BadCastException If compared container Objects are not of the same type.
 */
bool Container::isLess(const Object& inRightObj) const
{
  const Container& lRightContainer = castObjectT<const Container&>(inRightObj);
  unsigned int lSizeCompared = Beagle_MinM(size(), lRightContainer.size());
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
 *  \brief Read a container from a Beagle input stream.
 *  \param ioIS Input stream to read the Container from.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void Container::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Bag"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of Container attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  if((!mTypeAlloc) && (lSizeUInt > size())) {
    throw Beagle_IOExceptionM(ioIS,
      std::string("Attribute size (") + lSizeStr +
      std::string(") is bigger than the actual size (") + uint2str(size()) +
      std::string("), and there is no type allocator to resize the container!")
    );
  }
  resize(lSizeUInt);
  for(size_type i=0; i<size(); ++i) {
    if(!(*this)[i]) {
      ioIS.extractStartTag(std::string("NullHandle"));
      ioIS.extractEndTag();
    }
    else ioIS >> *(*this)[i];
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Resize the container and allocate object when the allocator is non-NULL, if necessary.
 *  \param inN New size of the container.
 */
void Container::resize(unsigned int inN)
{
  if(!mTypeAlloc) std::vector<Object::Handle>::resize(inN);
  else {
    unsigned int lActualSize = size();
    if(inN < lActualSize) {
      for(size_type i=inN; i<lActualSize; i++) (*this)[i] = NULL;
    }
    std::vector<Object::Handle>::resize(inN);
    if(inN > lActualSize) {
      for(size_type i=lActualSize; i<inN; i++) (*this)[i] = mTypeAlloc->allocate();
    }
  }
}


/*!
 *  \brief Resize the container and allocate object when the allocator is non-NULL, if necessary.
 *  \param inN New size of the container.
 *  \param inModel Model of object to use to allocate the new value of the container.
 */
void Container::resize(unsigned int inN, const Object& inModel)
{
  if(!mTypeAlloc) std::vector<Object::Handle>::resize(inN);
  else {
    unsigned int lActualSize = size();
    if(inN < lActualSize) {
      for(size_type i=inN; i<lActualSize; i++) (*this)[i] = NULL;
    }
    std::vector<Object::Handle>::resize(inN);
    if(inN > lActualSize) {
      for(size_type i=lActualSize; i<inN; i++) (*this)[i] = mTypeAlloc->clone(inModel);
    }
  }
}


/*!
 *  \brief Write a Container into a Beagle output stream.
 *  \param ioOS Output stream to read the Container to.
 *  \throw Beagle::IOException If writing into the stream problems occured.
 */
void Container::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Bag"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  for(size_type i=0; i<size(); ++i) {
    if(!(*this)[i]) {
      ioOS.insertStartTag(std::string("NullHandle"));
      ioOS.insertEndTag();
    }
    else ioOS << *(*this)[i];
  }
  ioOS.insertEndTag();
}

