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
 *  \file    beagle/src/Randomizer.cpp
 *  \brief   Source code of class Randomizer.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 21:09:22 $
 */

#include <cmath>

#include "beagle/Randomizer.hpp"
#include "beagle/System.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a randomizer.
 */
Randomizer::Randomizer() :
  mSeed(NULL),
  mInitialized(false),
  mGaussDual(0.0),
  mGaussSet(false)
{ }


/*!
 *  \brief Initialize the randomizer. The initial seed value is the timer.
 *  \param ioSystem Reference to the system.
 */
void Randomizer::initialize(System& ioSystem)
{
 if(ioSystem.getRegister().isRegistered(std::string("randomizer.seed"))) {
    mSeed = castHandleT<Long>(ioSystem.getRegister().getEntry(std::string("randomizer.seed")));
  } else {
    mSeed = new Long(0);
    Register::Description lDescription(
      std::string("Randomizer seed"),
      std::string("Long"),
      std::string("0"),
      std::string("Randomizer seed to generate the random values. ")+
      std::string("If the seed is zero, it will be assigned to the system time.")
    );
    ioSystem.getRegister().addEntry(std::string("randomizer.seed"), mSeed, lDescription);
  }
}


/*!
 *  \brief Generate a floating-point number following a Gaussian distribution.
 *  \param inMu Mean of the Gaussain distribution.
 *  \param inSigma Standard-error of the Gaussian distribution.
 */
double Randomizer::rollGaussian(double inMu, double inSigma)
{
  double lFact,lRSQ,lV1,lV2;

  if(mGaussSet == false) {
    do {
      lV1 = 2.0 * rollUniform(0.0, 1.0) - 1.0;
      lV2 = 2.0 * rollUniform(0.0, 1.0) - 1.0;
      lRSQ = lV1*lV1 + lV2*lV2;
    } while(lRSQ >= 1.0 || lRSQ == 0.0);
    lFact = std::sqrt(-2.0 * std::log(lRSQ) / lRSQ);
    mGaussDual = lV1*lFact;
    mGaussSet = true;
    return lV2*lFact*inSigma + inMu;
  } else {
    mGaussSet = false;
    return mGaussDual*inSigma + inMu;
  }
}


/*!
 *  \brief Generate a integer following an uniform discrete distribution.
 *  \param inLower Lower bound of the distribution.
 *  \param inUpper Upper bound of the distribution.
 */
long Randomizer::rollInteger(long inLower, long inUpper)
{
  Beagle_AssertM(inLower <= inUpper);
  long lInteger = (long)(inLower + (inUpper - inLower + 1) * rollUniform());
  if(lInteger > inUpper) lInteger = inUpper;
  return lInteger;
}

