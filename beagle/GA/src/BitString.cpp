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
 *  \file    GA/src/BitString.cpp
 *  \brief   Source code of class GA::BitString.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 19, 2002
 *
 *  $Id: BitString.cpp,v 1.5 2002/03/20 21:00:08 cgagne Exp cgagne $
 */

#include <algorithm>

#include "beagle/GA/BitString.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/IOException.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a bit string.
 *  \param inSize Size of the bit string.
 *  \param inModel Default values of the bits.
 */
GA::BitString::BitString(unsigned int inSize, bool inModel) :
  std::vector<bool>(inSize, inModel)
{ }


/*!
 *  \brief Decode the value of the bit string into a vector of floatin-point numbers.
 *  \param inKeys Decoding keys used to tranform the bit string.
 *  \param outVector Vector of floating-point number containing the decoded values.
 */
void GA::BitString::decode(const std::vector<GA::BitString::DecodingKey>& inKeys,
                           std::vector<long double>& outVector) const
{
  #if Beagle_NoDebug != 1
  unsigned int lNbBits = 0;
  for(unsigned int i=0; i<inKeys.size(); i++) {
    if(inKeys[i].mLowerBound >= inKeys[i].mUpperBound) {
      throw ValidationException(
        std::string("In GA::BitString::decode(): ") +
        std::string("The lower bound value of the ") + uint2str(i+1) +
        std::string("th key (") + dbl2str(inKeys[i].mLowerBound) +
        std::string(") is bigger or equal to the associated upper bound (") +
        dbl2str(inKeys[i].mUpperBound) + std::string(") !")
      );
    }
    if((inKeys[i].mEncoding < 1) || (inKeys[i].mEncoding > 8*sizeof(unsigned long long))) {
      throw ValidationException(
        std::string("In GA::BitString::decode(): ") +
        std::string("The ") + uint2str(i+1) + std::string("th encoding value (") +
        uint2str(inKeys[i].mEncoding) +
        std::string(") is not in the valid interval (which is [1,")+
        uint2str(8*sizeof(unsigned long long))+std::string("]) !")
      );
    }
    lNbBits += inKeys[i].mEncoding;
  }

  if(lNbBits != size()) {
    throw ValidationException(
      std::string("In GA::BitString::decode(): ") +
      std::string("The total number of bits specified by the encoding keys (") +
      uint2str(lNbBits) +
      std::string(") is different from the number of bits of the genotype string (") +
      uint2str(size()) + std::string(") !")
    );
  }
  #endif // Beagle_NoDebug != 1

  outVector.resize(inKeys.size());
  const_iterator lBit = begin();
  for(unsigned int j=0; j<inKeys.size(); j++) {
    unsigned long long lGene=0;
    for(unsigned int k=0; k<inKeys[j].mEncoding; ++k, ++lBit) {
      lGene <<= 1;
      lGene |= (*lBit) ? 1 : 0;
    }
    unsigned long long lDiv = 1;
    lDiv <<= inKeys[j].mEncoding;
    outVector[j] =
      inKeys[j].mLowerBound +
      (lGene * (inKeys[j].mUpperBound - inKeys[j].mLowerBound)) / ( lDiv - 1 );
  }
}


/*!
 *  Returns true if the range [ 0, min(end(),inRightObj.end()) )
 *  are identical when compared element-by-element, and otherwise returns false.
 *
 *  \brief Test if two bit strings are equals.
 *  \param inRightObj Second bit string used for the comparison.
 *  \return True if bit strings are equal, false if not.
 */
bool GA::BitString::isEqual(const Object& inRightObj) const
{
  const GA::BitString& lRightBS = object_cast<const GA::BitString&>(inRightObj);
  unsigned int lSizeCompared = Beagle_MinM(size(),lRightBS.size());
  return std::equal(begin(), begin()+lSizeCompared, lRightBS.begin());
}


/*!
 *  Returns true if the actual bit string is lexicographically less than the right object
 *  in the range [ 0, min(end(),inRightObj.end()) ) when compared element-by-element,
 *  and otherwise returns false.
 *
 *  \brief Test the ordering of two bit strings.
 *  \param inRightObj Second bit string used for the ordering test.
 *  \return True if the actual bit string is before the second, false if not.
 */
bool GA::BitString::isLess(const Object& inRightObj) const
{
  const GA::BitString& lRightBS = object_cast<const GA::BitString&>(inRightObj);
  unsigned int lSizeCompared = Beagle_MinM(size(),lRightBS.size());
  return std::lexicographical_compare(begin(), begin()+lSizeCompared,
                                      lRightBS.begin(), lRightBS.begin()+lSizeCompared);
}


/*!
 *  \brief Read a bit string from an input stream.
 *  \param ioIS Input stream from which the bit string is read.
 *  \throw IOException If a reading error occured (generally bad file format)!
 */
void GA::BitString::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Genotype");
  std::string lTypeStr;
  bool lTypePresent = ioIS.extractAttribute(std::string("type"), lTypeStr);
  if(lTypePresent==false)
    throw Beagle_IOExceptionM(ioIS, std::string("Bit string type of the genotype is not present!"));
  if(lTypeStr != std::string("bitstring"))
    throw Beagle_IOExceptionM(ioIS, std::string("BitString: Type of genotype mismatch!"));

  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(lSizePresent==false)
    throw Beagle_IOExceptionM(ioIS, std::string("Size of the bit string is not present!"));
  resize(str2uint(lSizeStr));

  for(unsigned int i=0; i<size(); i++) {
    char lBuf = '\0';
    ioIS >> lBuf;
    if((lBuf != '0') && (lBuf != '1'))
      throw Beagle_IOExceptionM(ioIS, std::string("Bit string value is not 0 or 1!"));
    (*this)[i] = ((lBuf == '0') ? false : true);
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Write a bit string into an output stream.
 *  \param ioOS Output stream into which the bit string is written.
 */
void GA::BitString::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Genotype"));
  ioOS.insertAttribute(std::string("type"), std::string("bitstring"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  for(unsigned int i=0; i<size(); i++) ioOS << ((*this)[i] ? '1' : '0');
  ioOS.insertEndTag();
}
