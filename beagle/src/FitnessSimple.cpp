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
 *  \file   beagle/src/FitnessSimple.cpp
 *  \brief  Source code of class FitnessSimple.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.31 $
 *  $Date: 2003/04/27 00:16:41 $
 */

#include <cmath>
#include <algorithm>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Fitness.hpp"
#include "beagle/FitnessSimple.hpp"
#include "beagle/Deme.hpp"
#include "beagle/Context.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/IsLessPointerPredicate.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Default construct a simple fitness object.
 */
FitnessSimple::FitnessSimple() :
  Fitness(false)
{ }


/*!
 *  \brief Construct a valid simple fitness object.
 *  \param inFitness Value of the fitness.
 */
FitnessSimple::FitnessSimple(float inFitness) :
  Fitness(true)
{
  setValue(inFitness);
}


/*!
 *  \brief Calculate statistics of a given deme.
 *  \param ioDeme Deme to evalute the statistics.
 *  \param ioContext Context of the evolution.
 */
void FitnessSimple::calculateStats(Deme& ioDeme, Context& ioContext) const
{
  Beagle_AssertM(ioDeme.size() > 0);

  const FitnessSimple::Handle lFirstIndivFitness =
    castHandleT<FitnessSimple>(ioDeme[0]->getFitness());
  double lSum = (double)lFirstIndivFitness->getValue();
  double lPow2Sum = pow2Of<double>((double)lFirstIndivFitness->getValue());
  float  lMax = lFirstIndivFitness->getValue();
  float  lMin = lFirstIndivFitness->getValue();
  for(unsigned int i=1; i<ioDeme.size(); i++) {
    const FitnessSimple::Handle lIndivFitness =
      castHandleT<FitnessSimple>(ioDeme[i]->getFitness());
    lSum     += (double)lIndivFitness->getValue();
    lPow2Sum += pow2Of<double>((double)lIndivFitness->getValue());
    lMax     = maxOf<float>(lMax, lIndivFitness->getValue());
    lMin     = minOf<float>(lMin, lIndivFitness->getValue());
  }

  float lAverage  = (float)lSum / ioDeme.size();
  float lStdError = (float)(lPow2Sum - (pow2Of<double>(lSum)/ioDeme.size())) / (ioDeme.size()-1);
  lStdError       = sqrt(lStdError);

  Stats& lStats = *ioDeme.getStats();
  lStats.setGenerationValues(std::string("deme")+uint2str(ioContext.getDemeIndex()+1),
                             ioContext.getGeneration(),
                             ioDeme.size(),
                             true);
  lStats.resize(1);
  lStats.back().mId  = "fitness";
  lStats.back().mAvg = lAverage;
  lStats.back().mStd = lStdError;
  lStats.back().mMax = lMax;
  lStats.back().mMin = lMin;
}


/*!
 *  \brief Test equality of two simple fitness measure.
 *  \param inRightObj Right measure to compare.
 *  \return True if the fitness are equal, false if not.
 */
bool FitnessSimple::isEqual(const Object& inRightObj) const
{
  const FitnessSimple& lRightFitness = castObjectT<const FitnessSimple&>(inRightObj);
  return mFitness == lRightFitness.mFitness;
}


/*!
 *  \brief Test order of two simple fitness measure.
 *  \param inRightObj Right measure to compare.
 *  \return True if the actual fitness is less from the right one, false if not.
 */
bool FitnessSimple::isLess(const Object& inRightObj) const
{
  const FitnessSimple& lRightFitness = castObjectT<const FitnessSimple&>(inRightObj);
  return mFitness < lRightFitness.mFitness;
}


/*!
 *  \brief Read a simple fitness from a Beagle input stream.
 *  \param ioIS Stream to use to read the fitness value.
 */
void FitnessSimple::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Fitness");
  std::string lTypeStr;
  bool lTypePresent = ioIS.extractAttribute("type", lTypeStr);
  if(lTypePresent==false) throw Beagle_IOExceptionM(ioIS, "Fitness type attribute is not present!");
  if(lTypeStr != "simple")
    throw Beagle_IOExceptionM(ioIS, "FitnessSimple: Type of fitness mismatch!");
  ioIS >> mFitness;
  ioIS.extractEndTag();
}


/*!
 *  \brief Set the fitness value and validity.
 *  \param inFitness New fitness value.
 */
void FitnessSimple::setValue(float inFitness)
{
  if(isFinite(inFitness) && (inFitness > 0.)) mFitness = inFitness;
  else mFitness = 0.;
  setValid();
}


/*!
 *  \brief Write a simple fitness into a Beagle output stream.
 *  \param ioOS Stream to use to write the fitness value.
 */
void FitnessSimple::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Fitness");
  ioOS.insertAttribute("type", "simple");
  ioOS << mFitness;
  ioOS.insertEndTag();
}

