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
 *  \file    RandomizerNR.cpp
 *  \brief   Source code of class RandomizerNR.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 06, 2002
 *
 *  $Id: RandomizerNR.cpp,v 1.2 2002/02/12 06:48:42 cgagne Exp cgagne $
 */

#include <ctime>

#include "beagle/RandomizerNR.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a randomizer NR.
 */
RandomizerNR::RandomizerNR() :
  mIY(-1),
  mIDUM(-1)
{ }


/*!
 *  \brief Initialize the randomizer state.
 *  \param inSeed Value of the seed. If equal to 0, set to timer value. Must be >= 0.
 */
void RandomizerNR::initRandomizer(long inSeed)
{
  Beagle_AssertM(inSeed >= 0);

  if(inSeed == 0) *mSeed = mIDUM = std::time(0);
  else *mSeed = mIDUM = inSeed;
  for(int j=Beagle_NTAB+7; j>=0; j--) {
    long lTemp = mIDUM / Beagle_IQ;
    mIDUM = Beagle_IA*(mIDUM - lTemp*Beagle_IQ) - Beagle_IR*lTemp;
    if(mIDUM < 0) mIDUM += Beagle_IM;
    if(j < Beagle_NTAB) mIV[j] = mIDUM;
  }
  mIY = mIV[0];
  mGaussSet = false;

  mInitialized = true;
}


/*!
 *  \brief Read the state of the randomizer from a beagle input stream.
 *  \param ioIS Input stream to read the randomizer NR from.
 */
void RandomizerNR::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Randomizer"));
  std::string lTypeStr;
  bool lTypePresent = ioIS.extractAttribute(std::string("type"), lTypeStr);
  if(!lTypePresent) throw Beagle_IOExceptionM(ioIS,"Type of randomizer attribute is not present!");
  if(lTypeStr != std::string("NR")) throw Beagle_IOExceptionM(ioIS,"Type of randomizer is not NR!");
  ioIS.extractStartTag(std::string("IY"));
  ioIS >> mIY;
  ioIS.extractEndTag();
  ioIS.extractStartTag(std::string("IDUM"));
  ioIS >> mIDUM;
  ioIS.extractEndTag();
  ioIS.extractStartTag(std::string("IV"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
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
  if(mInitialized==false) initRandomizer(mSeed->getWrappedValue());

  double lTemp;
  long lK = mIDUM / Beagle_IQ;
  mIDUM = Beagle_IA*(mIDUM - lK*Beagle_IQ) - Beagle_IR*lK;
  if(mIDUM < 0) mIDUM += Beagle_IM;
  int lJ = (int)(mIY/Beagle_NDIV);
  mIY = mIV[lJ];
  mIV[lJ] = mIDUM;
  if((lTemp = Beagle_AM*mIY) > Beagle_RNMX) return (Beagle_RNMX*(inUpper-inLower) + inLower);
  else return (lTemp*(inUpper-inLower) + inLower);
}


/*!
 *  \brief Write the state of the randomizer into a Beagle outpu stream.
 *  \param ioOS Output stream to write the randomizer into.
 */
void RandomizerNR::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Randomizer"));
  ioOS.insertAttribute(std::string("type"),std::string("NR"));
  ioOS.insertStartTag(std::string("Seed"));
  ioOS << *mSeed;
  ioOS.insertEndTag();
  ioOS.insertStartTag(std::string("IY"));
  ioOS << mIY;
  ioOS.insertEndTag();
  ioOS.insertStartTag(std::string("IDUM"));
  ioOS << mIDUM;
  ioOS.insertEndTag();
  ioOS.insertStartTag(std::string("IV"));
  ioOS.insertAttribute(std::string("size"),std::string(uint2str(Beagle_NTAB)));
  for(unsigned int i=0; i<Beagle_NTAB-1; i++) ioOS << mIV[i] << " ";
  ioOS << mIV[Beagle_NTAB-1];
  ioOS.insertEndTag();
  ioOS.insertEndTag();
}


