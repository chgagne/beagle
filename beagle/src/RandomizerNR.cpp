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
 *  \file   beagle/src/RandomizerNR.cpp
 *  \brief  Source code of class RandomizerNR.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/03/19 21:21:54 $
 */

#include <ctime>

#include "beagle/RandomizerNR.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a randomizer NR.
 */
RandomizerNR::RandomizerNR() :
  mIY(-1),
  mIDUM(0)
{ }


/*!
 *  \brief Initialize the randomizer state.
 *  \param inState Value of the state. If 0, set to seed value (if seed 0, set to timer value).
 */
void RandomizerNR::initRandomizer(long inState)
{
  Beagle_AssertM(mSeed->getWrappedValue() >= 0);

  if(inState == 0) {
    if(mSeed->getWrappedValue() == 0) mIDUM = *mSeed = (const long)time(0);
    else mIDUM = *mSeed;
  }
  else mIDUM = inState;

  for(int j=Beagle_NTAB+7; j>=0; j--) {
    long lTemp = mIDUM / Beagle_IQ;
    mIDUM = Beagle_IA*(mIDUM - lTemp*Beagle_IQ) - Beagle_IR*lTemp;
    if(mIDUM < 0) mIDUM += Beagle_IM;
    if(j < Beagle_NTAB) mIV[j] = mIDUM;
  }
  mIY = mIV[0];
  *mState = mIDUM;
}


/*!
 *  \brief Read the state of the randomizer from a beagle input stream.
 *  \param ioIS Input stream to read the randomizer NR from.
 */
void RandomizerNR::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Randomizer");
  std::string lTypeStr;
  bool lTypePresent = ioIS.extractAttribute("type", lTypeStr);
  if(!lTypePresent) throw Beagle_IOExceptionM(ioIS,"Type of randomizer attribute is not present!");
  if(lTypeStr != "NR") throw Beagle_IOExceptionM(ioIS,"Type of randomizer is not NR!");
  ioIS.extractStartTag("Seed");
  ioIS >> *mSeed;
  ioIS.extractEndTag();
  ioIS.extractStartTag("State");
  ioIS >> *mState;
  ioIS.extractEndTag();
  ioIS.extractStartTag("IY");
  ioIS >> mIY;
  ioIS.extractEndTag();
  ioIS.extractStartTag("IDUM");
  ioIS >> mIDUM;
  ioIS.extractEndTag();
  ioIS.extractStartTag("IV");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size attribute IV attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);
  if(lSizeUInt != Beagle_NTAB) throw Beagle_IOExceptionM(ioIS,"Bad size of IV attribute!");
  for(unsigned int i=0; i<Beagle_NTAB; i++) ioIS >> mIV[i];
  ioIS.extractEndTag();
  ioIS.extractEndTag();
}


/*!
 *  \brief Generate a number following a uniform distribution in the interval [inLower,inUpper].
 *  \param inLower Lower bound of the uniform distribution.
 *  \param inUpper Upper bound of the uniform distribution.
 *  \return Random number generated in [inLower,inUpper].
 */
double RandomizerNR::rollUniform(double inLower, double inUpper)
{
  Beagle_AssertM(inUpper > inLower);
  if((mState->getWrappedValue()==0) || (mState->getWrappedValue()!=mIDUM)) initRandomizer(*mState);
  double lTemp;
  long lK = mIDUM / Beagle_IQ;
  mIDUM = Beagle_IA*(mIDUM - lK*Beagle_IQ) - Beagle_IR*lK;
  if(mIDUM < 0) mIDUM += Beagle_IM;
  int lJ = (int)(mIY/Beagle_NDIV);
  mIY = mIV[lJ];
  *mState = mIV[lJ] = mIDUM;
  if((lTemp = Beagle_AM*mIY) > Beagle_RNMX) return (Beagle_RNMX*(inUpper-inLower) + inLower);
  else return (lTemp*(inUpper-inLower) + inLower);
}


/*!
 *  \brief Write the state of the randomizer into a Beagle outpu stream.
 *  \param ioOS Output stream to write the randomizer into.
 */
void RandomizerNR::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Randomizer");
  ioOS.insertAttribute("type","NR");
  ioOS.insertStartTag("Seed");
  ioOS << *mSeed;
  ioOS.insertEndTag();
  ioOS.insertStartTag("State");
  ioOS << *mState;
  ioOS.insertEndTag();
  ioOS.insertStartTag("IY");
  ioOS << mIY;
  ioOS.insertEndTag();
  ioOS.insertStartTag("IDUM");
  ioOS << mIDUM;
  ioOS.insertEndTag();
  ioOS.insertStartTag("IV");
  ioOS.insertAttribute("size",uint2str(Beagle_NTAB));
  for(unsigned int i=0; i<Beagle_NTAB-1; i++) ioOS << mIV[i] << " ";
  ioOS << mIV[Beagle_NTAB-1];
  ioOS.insertEndTag();
  ioOS.insertEndTag();
}


