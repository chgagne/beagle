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
 *  \file   beagle/GA/src/BitString.cpp
 *  \brief  Source code of class GA::BitString.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.20 $
 *  $Date: 2003/05/28 14:15:36 $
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
                           std::vector<double>& outVector) const
{
  #ifdef BEAGLE_HAVE_LONG_LONG
  typedef unsigned long long EndodingType;
  #else // BEAGLE_HAVE_LONG_LONG
  typedef unsigned long EndodingType;
  #endif // BEAGLE_HAVE_LONG_LONG

  #ifndef BEAGLE_NDEBUG
  unsigned int lNbBits = 0;
  for(unsigned int i=0; i<inKeys.size(); i++) {
    if(inKeys[i].mLowerBound >= inKeys[i].mUpperBound) {
      std::string lMessage = "In GA::BitString::decode(): ";
      lMessage += "The lower bound value of the ";
      lMessage += uint2ordinal(i+1);
      lMessage += " key (";
      lMessage += dbl2str(inKeys[i].mLowerBound);
      lMessage += ") is bigger or equal to the associated upper bound (";
      lMessage += dbl2str(inKeys[i].mUpperBound);
      lMessage += ") !";
      throw ValidationException(lMessage);
    }
    if((inKeys[i].mEncoding < 1) || (inKeys[i].mEncoding >= 8*sizeof(EndodingType))) {
      std::string lMessage = "In GA::BitString::decode(): ";
      lMessage += "The ";
      lMessage += uint2ordinal(i+1);
      lMessage += " encoding value (";
      lMessage += uint2str(inKeys[i].mEncoding);
      lMessage += ") is not in the valid interval (which is [1,";
      lMessage += uint2str((8*sizeof(EndodingType))-1);
      lMessage += "]) !";
      throw ValidationException(lMessage);
    }
    lNbBits += inKeys[i].mEncoding;
  }

  if(lNbBits != size()) {
    std::string lMessage = "In GA::BitString::decode(): ";
    lMessage += "The total number of bits specified by the encoding keys (";
    lMessage += uint2str(lNbBits);
    lMessage += ") is different from the number of bits of the genotype string (";
    lMessage += uint2str(size());
    lMessage += ") !";
    throw ValidationException(lMessage);
  }
  #endif // BEAGLE_NDEBUG
  
  outVector.resize(inKeys.size());
  const_iterator lBit = begin();
  for(unsigned int j=0; j<inKeys.size(); j++) {
    EndodingType lGene=0;
    for(unsigned int k=0; k<inKeys[j].mEncoding; ++k, ++lBit) {
      lGene <<= 1;
      lGene |= (*lBit) ? 1 : 0;
    }
    EndodingType lDiv = ~0;
    lDiv <<= inKeys[j].mEncoding;
    lDiv = ~lDiv;
    double lTempVal = double(lGene) / double(lDiv);
    outVector[j] =
     inKeys[j].mLowerBound + (lTempVal * (inKeys[j].mUpperBound - inKeys[j].mLowerBound));
  }
}


/*!
 *  \brief  Test if two bit strings are equals.
 *  \param  inRightObj Second bit string used for the comparison.
 *  \return True if bit strings are equal, false if not.
 *  \par Note:
 *    Returns true if the range [ 0, min(end(),inRightObj.end()) )
 *    are identical when compared element-by-element, and otherwise returns false.
 */
bool GA::BitString::isEqual(const Object& inRightObj) const
{
  const GA::BitString& lRightBS = castObjectT<const GA::BitString&>(inRightObj);
  unsigned int lSizeCompared = minOf<unsigned int>(size(), lRightBS.size());
  return std::equal(begin(), begin()+lSizeCompared, lRightBS.begin());
}


/*!
 *  \brief  Test the ordering of two bit strings.
 *  \param  inRightObj Second bit string used for the ordering test.
 *  \return True if the actual bit string is before the second, false if not.
 *  \par Note:
 *    Returns true if the actual bit string is lexicographically less than the right object
 *    in the range [ 0, min(end(),inRightObj.end()) ) when compared element-by-element,
 *    and otherwise returns false.
 */
bool GA::BitString::isLess(const Object& inRightObj) const
{
  const GA::BitString& lRightBS = castObjectT<const GA::BitString&>(inRightObj);
  unsigned int lSizeCompared = minOf<unsigned int>(size(),lRightBS.size());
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
  bool lTypePresent = ioIS.extractAttribute("type", lTypeStr);
  if(lTypePresent==false)
    throw Beagle_IOExceptionM(ioIS, "Bit string type of the genotype is not present!");
  if(lTypeStr != "bitstring")
    throw Beagle_IOExceptionM(ioIS, "BitString: Type of genotype mismatch!");

  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(lSizePresent==false)
    throw Beagle_IOExceptionM(ioIS, "Size of the bit string is not present!");
  resize(str2uint(lSizeStr));

  for(unsigned int i=0; i<size(); i++) {
    char lBuf = '\0';
    ioIS >> lBuf;
    if((lBuf != '0') && (lBuf != '1'))
      throw Beagle_IOExceptionM(ioIS, "Bit string value is not 0 or 1!");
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
  ioOS.insertStartTag("Genotype");
  ioOS.insertAttribute("type", "bitstring");
  ioOS.insertAttribute("size", uint2str(size()));
  for(unsigned int i=0; i<size(); i++) ioOS << ((*this)[i] ? '1' : '0');
  ioOS.insertEndTag();
}
