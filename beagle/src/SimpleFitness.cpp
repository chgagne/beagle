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
 *  \file    beagle/src/SimpleFitness.cpp
 *  \brief   Source code of class SimpleFitness.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2002/06/13 04:07:01 $
 */

#include <cmath>
#include <algorithm>

#include "beagle/Fitness.hpp"
#include "beagle/SimpleFitness.hpp"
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
SimpleFitness::SimpleFitness() :
  Fitness(false)
{ }


/*!
 *  \brief Construct a valid simple fitness object.
 *  \param inFitness Value of the fitness.
 */
SimpleFitness::SimpleFitness(float inFitness) :
  Fitness(true)
{
  setValue(inFitness);
}


/*!
 *  \brief Calculate statistics of a given deme.
 *  \param inDeme Deme to evalute the statistics.
 *  \param inContext Context of the evolution.
 *  \return Handle to a generationnal statistics of the given deme.
 */
GenerationStats::Handle SimpleFitness::calculateStats(const Deme& inDeme,
                                                      const Context& inContext) const
{
  Beagle_AssertM(inDeme.size() > 0);

  Individual::Bag lPop;
  lPop.resize(inDeme.size());
  for(unsigned int k=0; k<lPop.size(); k++) lPop[k] = inDeme[k];
  std::sort(lPop.begin(), lPop.end(), IsLessPointerPredicate());

  GenerationStats::Handle lGenStats = new GenerationStats(new MeasureStats::Alloc, 1);
  (*lGenStats)[0]->setTag(std::string("SFit"));
  (*lGenStats)[0]->setGeneration(inContext.getGeneration());
  (*lGenStats)[0]->setPopSize(inDeme.size());

  const SimpleFitness::Handle lFirstIndivFitness =
    castHandleT<SimpleFitness>(lPop[0]->getFitness());
  float lSum = lFirstIndivFitness->getValue();
  float lPow2Sum = Beagle_Pow2M(lFirstIndivFitness->getValue());
  for(unsigned int i=1; i<lPop.size(); i++) {
    const SimpleFitness::Handle lIndivFitness =
      castHandleT<SimpleFitness>(lPop[i]->getFitness());
    lSum += lIndivFitness->getValue();
    lPow2Sum += Beagle_Pow2M(lIndivFitness->getValue());
  }

  MeasureStats::Measure lMeasure;
  lMeasure.mAverage  = lSum / lPop.size();
  lMeasure.mStdError = (lPow2Sum - (Beagle_Pow2M(lSum) / lPop.size())) / (lPop.size() - 1);
  lMeasure.mStdError = std::sqrt(lMeasure.mStdError);

  const SimpleFitness::Handle lMaxFit =
    castHandleT<SimpleFitness>(lPop[lPop.size() - 1]->getFitness());
  lMeasure.mMaximum  = lMaxFit->getValue();
  const SimpleFitness::Handle l3rdQrtFit = castHandleT<SimpleFitness>(
    lPop[(unsigned int)(0.75 * float(lPop.size())) - 1]->getFitness());
  lMeasure.m3rdQrt   = l3rdQrtFit->getValue();
  const SimpleFitness::Handle lMedianFit = castHandleT<SimpleFitness>(
    lPop[(unsigned int)(0.5 * float(lPop.size())) - 1]->getFitness());
  lMeasure.mMedian   = lMedianFit->getValue();
  const SimpleFitness::Handle l1stQrtFit = castHandleT<SimpleFitness>(
    lPop[(unsigned int)(0.25 * float(lPop.size())) - 1]->getFitness());
  lMeasure.m1stQrt   = l1stQrtFit->getValue();
  const SimpleFitness::Handle lMinFit =
    castHandleT<SimpleFitness>(lPop[0]->getFitness());
  lMeasure.mMinimum  = lMinFit->getValue();
  (*lGenStats)[0]->setMeasure(lMeasure);

  return lGenStats;
}


/*!
 *  \brief Test equality of two simple fitness measure.
 *  \param inRightObj Right measure to compare.
 *  \return True if the fitness are equal, false if not.
 */
bool SimpleFitness::isEqual(const Object& inRightObj) const
{
  const SimpleFitness& lRightFitness = castObjectT<const SimpleFitness&>(inRightObj);
  return mFitness == lRightFitness.mFitness;
}


/*!
 *  \brief Test order of two simple fitness measure.
 *  \param inRightObj Right measure to compare.
 *  \return True if the actual fitness is less from the right one, false if not.
 */
bool SimpleFitness::isLess(const Object& inRightObj) const
{
  const SimpleFitness& lRightFitness = castObjectT<const SimpleFitness&>(inRightObj);
  return mFitness < lRightFitness.mFitness;
}


/*!
 *  \brief Read a simple fitness from a Beagle input stream.
 *  \param ioIS Stream to use to read the fitness value.
 */
void SimpleFitness::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Fitness"));
  std::string lTypeStr;
  bool lTypePresent = ioIS.extractAttribute(std::string("type"), lTypeStr);
  if(lTypePresent==false)
    throw Beagle_IOExceptionM(ioIS, std::string("Fitness type attribute is not present!"));
  if(lTypeStr != std::string("simple"))
    throw Beagle_IOExceptionM(ioIS, std::string("SimpleFitness: Type of fitness mismatch!"));

  ioIS >> mFitness;
  ioIS.extractEndTag();
}


/*!
 *  \brief Set the fitness value and validity.
 *  \param inFitness New fitness value.
 */
void SimpleFitness::setValue(float inFitness)
{
#if Beagle_UseGCCEXT == 1
  if(isfinite(inFitness) && (inFitness > 0.))
    mFitness = inFitness;
  else mFitness = 0.;
#else // Beagle_UseGCCEXT == 1
  if(inFitness > 0.) mFitness = inFitness;
  else mFitness = 0.;
#endif // Beagle_UseGCCEXT == 1
  mFitness = inFitness;
  setValid();
}


/*!
 *  \brief Write a simple fitness into a Beagle output stream.
 *  \param ioOS Stream to use to write the fitness value.
 */
void SimpleFitness::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Fitness"));
  ioOS.insertAttribute(std::string("type"), std::string("simple"));
  ioOS << mFitness;
  ioOS.insertEndTag();
}

