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
 *  \file    UniformBag.cpp
 *  \brief   Source code of class UniformBag.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 22, 2001
 *
 *  $Id: UniformBag.cpp,v 1.5 2002/03/11 15:19:57 cgagne Exp cgagne $
 */

#include "beagle/UniformBag.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif // Beagle_UseRTTI == 1

using namespace Beagle;


/*!
 *  \brief Construct an empty bag, that will be fill of the Object type.
 *  \param inN Initial size of the bag.
 */
UniformBag::UniformBag(unsigned int inN) :
  mTypeAlloc(new Object::Alloc)
{
  resize(inN);
}


/*!
 *  \brief Construct an empty bag, that will be fill of the Object type.
 *  \param inN Initial size of the bag.
 *  \param inModel Model of object to use to allocate the new value of the uniform bag.
 */
UniformBag::UniformBag(unsigned int inN, const Object& inModel) :
  mTypeAlloc(new Object::Alloc)
{
  resize(inN, inModel);
}


/*!
 *  \brief Construct a bag of the size given, that is fill of an homogeneous types.
 *  \param inTypeAlloc Allocator use to fill the uniform bag.
 *  \param inN Initial size of the bag.
 */
UniformBag::UniformBag(Object::Alloc::Handle inTypeAlloc, unsigned int inN) :
  mTypeAlloc(inTypeAlloc)
{
  resize(inN);
}


/*!
 *  \brief Construct a bag of the size given, that is fill of an homogeneous types.
 *  \param inTypeAlloc Allocator use to fill the uniform bag.
 *  \param inN Initial size of the bag.
 *  \param inModel Model of object to use to allocate the new value of the uniform bag.
 */
UniformBag::UniformBag(Object::Alloc::Handle inTypeAlloc,
                       unsigned int inN, const Object& inModel) :
  mTypeAlloc(inTypeAlloc)
{
  resize(inN, inModel);
}


/*!
 *  Copy contruct a bag from another.
 *  \param inOriginal Original uniform bag to copy.
 */
UniformBag::UniformBag(const UniformBag& inOriginal) :
  mTypeAlloc(inOriginal.mTypeAlloc)
{
  UniformBag::operator=(inOriginal);
}


/*!
 *  \brief Make a deep copy of a given uniform bag into the actual.
 *  \param inOriginal Original uniform bag to copy.
 */
UniformBag& UniformBag::operator=(const UniformBag& inOriginal)
{
  if(&inOriginal == this) return *this;
  resize(0);
  mTypeAlloc = inOriginal.mTypeAlloc;
  for(unsigned int i=0; i<inOriginal.size(); i++) {
    Object::Handle inObjCopy = mTypeAlloc->clone(*(inOriginal[i]));
    push_back(inObjCopy);
  }
  return *this;
}


/*!
 *  \brief Convert a uniform bag into a basic bag.
 *  \param outBag Result of the conversion of the uniform bag.
 */
void UniformBag::convertIntoBag(Bag& outBag)
{
  outBag.resize(size());
  for(size_type i=0; i<size(); i++) outBag[i] = (*this)[i];
}


/*!
 *  \brief Read an uniform bag from a Beagle input stream.
 *  \param ioIS Input stream to read the uniform bag from.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void UniformBag::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Bag"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of bag attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  resize(lSizeUInt);
  std::string lBagType;
  bool lTypePresent = ioIS.extractAttribute(std::string("type"), lBagType);
  if(!lTypePresent) throw Beagle_IOExceptionM(ioIS,"Bag type attribute is not present!");
  if(lBagType != std::string("uniform"))
    throw Beagle_IOExceptionM(ioIS,"Bag type attribute is not mixed (but it should)!");
  for(size_type i=0; i<size(); ++i) ioIS >> *(*this)[i];
  ioIS.extractEndTag();
}


/*!
 *  \brief Resize the uniform bag by allocating object if necessary
 *  \param inN New size of the uniform bag.
 */
void UniformBag::resize(unsigned int inN)
{
  unsigned int lActualSize = size();
  if(inN < lActualSize) {
    for(size_type i=inN; i<lActualSize; i++) (*this)[i] = NULL;
  }
  std::vector<Pointer>::resize(inN);
  if(inN > lActualSize) {
    for(size_type i=lActualSize; i<inN; i++) (*this)[i] = mTypeAlloc->allocate();
  }
}


/*!
 *  \brief Resize the uniform bag by allocating object if necessary
 *  \param inN New size of the uniform bag.
 *  \param inModel Model of object to use to allocate the new value of the uniform bag.
 */
void UniformBag::resize(unsigned int inN, const Object& inModel)
{
  unsigned int lActualSize = size();
  if(inN < lActualSize) {
    for(size_type i=inN; i<lActualSize; i++) (*this)[i] = NULL;
  }
  std::vector<Pointer>::resize(inN);
  if(inN > lActualSize) {
    for(size_type i=lActualSize; i<inN; i++) (*this)[i] = mTypeAlloc->clone(inModel);
  }
}


/*!
 *  \brief Write an uniform bag into a Beagle output stream.
 *  \param ioOS Output stream to read the uniform bag to.
 *  \throw Beagle::IOException If writing into the stream problems occured.
 */
void UniformBag::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Bag"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  ioOS.insertAttribute(std::string("type"), std::string("uniform"));
//#if Beagle_UseRTTI == 1
//  ioOS.insertAttribute(std::string("id"), std::string(typeid(*this).name()));
//#endif // Beagle_UseRTTI == 1
  for(size_type i=0; i<size(); ++i) ioOS << *(*this)[i];
  ioOS.insertEndTag();
}
