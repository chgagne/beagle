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
 *  \file    beagle/GP/src/KozaFitness.cpp
 *  \brief   Source code of class KozaFitness.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2002/06/13 04:07:01 $
 */

#include <cmath>
#include <algorithm>

#include "beagle/Fitness.hpp"
#include "beagle/GP/KozaFitness.hpp"
#include "beagle/Deme.hpp"
#include "beagle/Context.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/IsLessPointerPredicate.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Default construct a Koza's fitness object.
 */
GP::KozaFitness::KozaFitness() :
  Fitness(false)
{ }


/*!
 *  \brief Construct a valid Koza's fitness object.
 *  \param inNormalizedFitness Normalized fitness value.
 *  \param inAdjustedFitness Adjusted fitness value.
 *  \param inStandardizedFitness Standardized fitness value.
 *  \param inRawFitness Raw fitness value.
 *  \param inHits Number of hits.
 */
GP::KozaFitness::KozaFitness(float inNormalizedFitness,
                             float inAdjustedFitness,
                             float inStandardizedFitness,
                             float inRawFitness,
                             unsigned int inHits)
{
  setFitness(inNormalizedFitness,inAdjustedFitness,inStandardizedFitness,
             inRawFitness,inHits);
}


/*!
 *  \brief Calculate statistics of a given deme.
 *  \param inDeme Deme to evalute the statistics.
 *  \param inContext Context of the evolution.
 *  \return Handle to a generationnal statistics of the given deme.
 */
GenerationStats::Handle GP::KozaFitness::calculateStats(const Beagle::Deme& inDeme,
                                                        const Beagle::Context& inContext) const
{
  Beagle_AssertM(inDeme.size() > 0);

  Individual::Bag lPop;
  lPop.resize(inDeme.size());
  for(unsigned int k=0; k<lPop.size(); k++) lPop[k] = inDeme[k];
  std::sort(lPop.begin(), lPop.end(), IsLessPointerPredicate());

  GenerationStats::Handle lGenStats = new GenerationStats(new MeasureStats::Alloc, 5);
  (*lGenStats)[0]->setTag(std::string("NorF"));
  (*lGenStats)[0]->setGeneration(inContext.getGeneration());
  (*lGenStats)[0]->setPopSize(inDeme.size());
  (*lGenStats)[1]->setTag(std::string("AdjF"));
  (*lGenStats)[1]->setGeneration(inContext.getGeneration());
  (*lGenStats)[1]->setPopSize(inDeme.size());
  (*lGenStats)[2]->setTag(std::string("StdF"));
  (*lGenStats)[2]->setGeneration(inContext.getGeneration());
  (*lGenStats)[2]->setPopSize(inDeme.size());
  (*lGenStats)[3]->setTag(std::string("RawF"));
  (*lGenStats)[3]->setGeneration(inContext.getGeneration());
  (*lGenStats)[3]->setPopSize(inDeme.size());
  (*lGenStats)[4]->setTag(std::string("Hits"));
  (*lGenStats)[4]->setGeneration(inContext.getGeneration());
  (*lGenStats)[4]->setPopSize(inDeme.size());

  const GP::KozaFitness::Handle lFirstIndivFitness =
    castHandleT<GP::KozaFitness>(lPop[0]->getFitness());
  float lSumNrm     = lFirstIndivFitness->getNormalizedFitness();
  float lPow2SumNrm = Beagle_Pow2M(lFirstIndivFitness->getNormalizedFitness());
  float lSumAdj     = lFirstIndivFitness->getAdjustedFitness();
  float lPow2SumAdj = Beagle_Pow2M(lFirstIndivFitness->getAdjustedFitness());
  float lSumStd     = lFirstIndivFitness->getStandardizedFitness();
  float lPow2SumStd = Beagle_Pow2M(lFirstIndivFitness->getStandardizedFitness());
  float lSumRaw     = lFirstIndivFitness->getRawFitness();
  float lPow2SumRaw = Beagle_Pow2M(lFirstIndivFitness->getRawFitness());
  float lSumHit     = lFirstIndivFitness->getHits();
  float lPow2SumHit = Beagle_Pow2M(lFirstIndivFitness->getHits());
  for(unsigned int i=1; i<lPop.size(); i++) {
    const GP::KozaFitness::Handle lIndivFitness =
      castHandleT<GP::KozaFitness>(lPop[i]->getFitness());
    lSumNrm     += lIndivFitness->getNormalizedFitness();
    lPow2SumNrm += Beagle_Pow2M(lIndivFitness->getNormalizedFitness());
    lSumAdj     += lIndivFitness->getAdjustedFitness();
    lPow2SumAdj += Beagle_Pow2M(lIndivFitness->getAdjustedFitness());
    lSumStd     += lIndivFitness->getStandardizedFitness();
    lPow2SumStd += Beagle_Pow2M(lIndivFitness->getStandardizedFitness());
    lSumRaw     += lIndivFitness->getRawFitness();
    lPow2SumRaw += Beagle_Pow2M(lIndivFitness->getRawFitness());
    lSumHit     += lIndivFitness->getHits();
    lPow2SumHit += Beagle_Pow2M(lIndivFitness->getHits());
  }

  MeasureStats::Measure lMeasureNrm;
  lMeasureNrm.mAverage  = lSumNrm / lPop.size();
  lMeasureNrm.mStdError = (lPow2SumNrm - (Beagle_Pow2M(lSumNrm) / lPop.size())) / (lPop.size() - 1);
  lMeasureNrm.mStdError = std::sqrt(lMeasureNrm.mStdError);
  MeasureStats::Measure lMeasureAdj;
  lMeasureAdj.mAverage  = lSumAdj / lPop.size();
  lMeasureAdj.mStdError = (lPow2SumAdj - (Beagle_Pow2M(lSumAdj) / lPop.size())) / (lPop.size() - 1);
  lMeasureAdj.mStdError = std::sqrt(lMeasureAdj.mStdError);
  MeasureStats::Measure lMeasureStd;
  lMeasureStd.mAverage  = lSumStd / lPop.size();
  lMeasureStd.mStdError = (lPow2SumStd - (Beagle_Pow2M(lSumStd) / lPop.size())) / (lPop.size() - 1);
  lMeasureStd.mStdError = std::sqrt(lMeasureStd.mStdError);
  MeasureStats::Measure lMeasureRaw;
  lMeasureRaw.mAverage  = lSumRaw / lPop.size();
  lMeasureRaw.mStdError = (lPow2SumRaw - (Beagle_Pow2M(lSumRaw) / lPop.size())) / (lPop.size() - 1);
  lMeasureRaw.mStdError = std::sqrt(lMeasureRaw.mStdError);
  MeasureStats::Measure lMeasureHit;
  lMeasureHit.mAverage  = lSumHit / lPop.size();
  lMeasureHit.mStdError = (lPow2SumHit - (Beagle_Pow2M(lSumHit) / lPop.size())) / (lPop.size() - 1);
  lMeasureHit.mStdError = std::sqrt(lMeasureHit.mStdError);
  const GP::KozaFitness::Handle lMaxFit =
    castHandleT<GP::KozaFitness>(lPop[lPop.size() - 1]->getFitness());
  lMeasureNrm.mMaximum = lMaxFit->getNormalizedFitness();
  lMeasureAdj.mMaximum = lMaxFit->getAdjustedFitness();
  lMeasureStd.mMaximum = lMaxFit->getStandardizedFitness();
  lMeasureRaw.mMaximum = lMaxFit->getRawFitness();
  lMeasureHit.mMaximum = lMaxFit->getHits();
  const GP::KozaFitness::Handle l3rdQrtFit = castHandleT<GP::KozaFitness>(
    lPop[(unsigned int)(0.75 * float(lPop.size())) - 1]->getFitness());
  lMeasureNrm.m3rdQrt = l3rdQrtFit->getNormalizedFitness();
  lMeasureAdj.m3rdQrt = l3rdQrtFit->getAdjustedFitness();
  lMeasureStd.m3rdQrt = l3rdQrtFit->getStandardizedFitness();
  lMeasureRaw.m3rdQrt = l3rdQrtFit->getRawFitness();
  lMeasureHit.m3rdQrt = l3rdQrtFit->getHits();
  const GP::KozaFitness::Handle lMedianFit = castHandleT<GP::KozaFitness>(
    lPop[(unsigned int)(0.5 * float(lPop.size())) - 1]->getFitness());
  lMeasureNrm.mMedian = lMedianFit->getNormalizedFitness();
  lMeasureAdj.mMedian = lMedianFit->getAdjustedFitness();
  lMeasureStd.mMedian = lMedianFit->getStandardizedFitness();
  lMeasureRaw.mMedian = lMedianFit->getRawFitness();
  lMeasureHit.mMedian = lMedianFit->getHits();
  const GP::KozaFitness::Handle l1stQrtFit = castHandleT<GP::KozaFitness>(
    lPop[(unsigned int)(0.25 * float(lPop.size())) - 1]->getFitness());
  lMeasureNrm.m1stQrt = l1stQrtFit->getNormalizedFitness();
  lMeasureAdj.m1stQrt = l1stQrtFit->getAdjustedFitness();
  lMeasureStd.m1stQrt = l1stQrtFit->getStandardizedFitness();
  lMeasureRaw.m1stQrt = l1stQrtFit->getRawFitness();
  lMeasureHit.m1stQrt = l1stQrtFit->getHits();
  const GP::KozaFitness::Handle lMinFit = castHandleT<GP::KozaFitness>(lPop[0]->getFitness());
  lMeasureNrm.mMinimum = lMinFit->getNormalizedFitness();
  lMeasureAdj.mMinimum = lMinFit->getAdjustedFitness();
  lMeasureStd.mMinimum = lMinFit->getStandardizedFitness();
  lMeasureRaw.mMinimum = lMinFit->getRawFitness();
  lMeasureHit.mMinimum = lMinFit->getHits();

  (*lGenStats)[0]->setMeasure(lMeasureNrm);
  (*lGenStats)[1]->setMeasure(lMeasureAdj);
  (*lGenStats)[2]->setMeasure(lMeasureStd);
  (*lGenStats)[3]->setMeasure(lMeasureRaw);
  (*lGenStats)[4]->setMeasure(lMeasureHit);

  return lGenStats;
}


/*!
 *  \brief Test equality of two Koza's fitness measure, using the normalized fitness.
 *  \param inRightObj Right measure to compare.
 *  \return True if the normalized fitness are equal, false if not.
 */
bool GP::KozaFitness::isEqual(const Object& inRightObj) const
{
  const GP::KozaFitness& lRightFitness = castObjectT<const GP::KozaFitness&>(inRightObj);
  return mNormalizedFitness == lRightFitness.mNormalizedFitness;
}


/*!
 *  \brief Test order of two Koza's fitness measure, using the normalized fitness.
 *  \param inRightObj Right measure to compare.
 *  \return True if the actual normalized fitness is less from the right one, false if not.
 */
bool GP::KozaFitness::isLess(const Object& inRightObj) const
{
  const GP::KozaFitness& lRightFitness = castObjectT<const GP::KozaFitness&>(inRightObj);
  return mNormalizedFitness < lRightFitness.mNormalizedFitness;
}


/*!
 *  \brief Read a Koza's fitness from a Beagle input stream.
 *  \param ioIS Stream to use to read the fitness values.
 */
void GP::KozaFitness::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Fitness"));
  std::string lTypeStr;
  bool lTypePresent = ioIS.extractAttribute(std::string("type"), lTypeStr);
  if(lTypePresent==false)
    throw Beagle_IOExceptionM(ioIS, std::string("Fitness type attribute is not present!"));
  if(lTypeStr != std::string("koza"))
    throw Beagle_IOExceptionM(ioIS, std::string("SimpleFitness: Type of fitness mismatch!"));
  ioIS.extractStartTag(std::string("Normalized"));
  ioIS >> mNormalizedFitness;
  ioIS.extractEndTag();
  ioIS.extractStartTag(std::string("Adjusted"));
  ioIS >> mAdjustedFitness;
  ioIS.extractEndTag();
  ioIS.extractStartTag(std::string("Standardized"));
  ioIS >> mStandardizedFitness;
  ioIS.extractEndTag();
  ioIS.extractStartTag(std::string("Raw"));
  ioIS >> mRawFitness;
  ioIS.extractEndTag();
  ioIS.extractStartTag(std::string("Hits"));
  ioIS >> mHits;
  ioIS.extractEndTag();
  ioIS.extractEndTag();
}


/*!
 *  \brief Set the fitness value and validity.
 *  \param inNormalizedFitness Normalized fitness value.
 *  \param inAdjustedFitness Adjusted fitness value.
 *  \param inStandardizedFitness Standardized fitness value.
 *  \param inRawFitness Raw fitness value.
 *  \param inHits Number of hits.
 */
void GP::KozaFitness::setFitness(float inNormalizedFitness,
                                 float inAdjustedFitness,
                                 float inStandardizedFitness,
                                 float inRawFitness,
                                 unsigned int inHits)
{
#if Beagle_UseGCCEXT == 1
  if(isfinite(inNormalizedFitness) && (inNormalizedFitness > 0.))
    mNormalizedFitness = inNormalizedFitness;
  else mNormalizedFitness = 0.;
  if(isfinite(inAdjustedFitness) && (inAdjustedFitness > 0.))
    mAdjustedFitness = inAdjustedFitness;
  else mAdjustedFitness = 0.;
  if(isfinite(inStandardizedFitness) && (inStandardizedFitness > 0.))
    mStandardizedFitness = inStandardizedFitness;
  else mStandardizedFitness = 0.;
  if(isfinite(inRawFitness) && (inRawFitness > 0.))
    mRawFitness = inRawFitness;
  else mRawFitness = 0.;
  if(isfinite(inHits) && (inHits > 0))
    mHits = inHits;
  else mHits = 0;
#else //Beagle_UseGCCEXT == 1
  if(inNormalizedFitness > 0.) mNormalizedFitness = inNormalizedFitness;
  else mNormalizedFitness = 0.;
  if(inAdjustedFitness > 0.) mAdjustedFitness = inAdjustedFitness;
  else mAdjustedFitness = 0.;
  if(inStandardizedFitness > 0.) mStandardizedFitness = inStandardizedFitness;
  else mStandardizedFitness = 0.;
  if(inRawFitness > 0.) mRawFitness = inRawFitness;
  else mRawFitness = 0.;
  if(inHits > 0) mHits = inHits;
  else mHits = 0;
#endif // Beagle_UseGCCEXT == 1
  setValid();
}


/*!
 *  \brief Write a Koza's fitness into a Beagle output stream.
 *  \param ioOS Stream to use to write the fitness values.
 */
void GP::KozaFitness::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Fitness"));
  ioOS.insertAttribute(std::string("type"), std::string("koza"));
  ioOS.insertStartTag(std::string("Normalized"));
  ioOS << mNormalizedFitness;
  ioOS.insertEndTag();
  ioOS.insertStartTag(std::string("Adjusted"));
  ioOS << mAdjustedFitness;
  ioOS.insertEndTag();
  ioOS.insertStartTag(std::string("Standardized"));
  ioOS << mStandardizedFitness;
  ioOS.insertEndTag();
  ioOS.insertStartTag(std::string("Raw"));
  ioOS << mRawFitness;
  ioOS.insertEndTag();
  ioOS.insertStartTag(std::string("Hits"));
  ioOS << mHits;
  ioOS.insertEndTag();
  ioOS.insertEndTag();
}

