/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/GP/src/KozaFitness.cpp
 *  \brief  Source code of class KozaFitness.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.20 $
 *  $Date: 2002/11/12 19:29:47 $
 */

#define _GNU_SOURCE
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
  Fitness(false),
  mNormalizedFitness(0.),
  mAdjustedFitness(0.),
  mStandardizedFitness(0.),
  mRawFitness(0.),
  mHits(0)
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
  (*lGenStats)[0]->setTag("NorF");
  (*lGenStats)[0]->setGeneration(inContext.getGeneration());
  (*lGenStats)[0]->setPopSize(inDeme.size());
  (*lGenStats)[1]->setTag("AdjF");
  (*lGenStats)[1]->setGeneration(inContext.getGeneration());
  (*lGenStats)[1]->setPopSize(inDeme.size());
  (*lGenStats)[2]->setTag("StdF");
  (*lGenStats)[2]->setGeneration(inContext.getGeneration());
  (*lGenStats)[2]->setPopSize(inDeme.size());
  (*lGenStats)[3]->setTag("RawF");
  (*lGenStats)[3]->setGeneration(inContext.getGeneration());
  (*lGenStats)[3]->setPopSize(inDeme.size());
  (*lGenStats)[4]->setTag("Hits");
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
  float lSumHit     = float(lFirstIndivFitness->getHits());
  float lPow2SumHit = Beagle_Pow2M(float(lFirstIndivFitness->getHits()));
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
  lMeasureNrm.mStdError = sqrt(lMeasureNrm.mStdError);
  MeasureStats::Measure lMeasureAdj;
  lMeasureAdj.mAverage  = lSumAdj / lPop.size();
  lMeasureAdj.mStdError = (lPow2SumAdj - (Beagle_Pow2M(lSumAdj) / lPop.size())) / (lPop.size() - 1);
  lMeasureAdj.mStdError = sqrt(lMeasureAdj.mStdError);
  MeasureStats::Measure lMeasureStd;
  lMeasureStd.mAverage  = lSumStd / lPop.size();
  lMeasureStd.mStdError = (lPow2SumStd - (Beagle_Pow2M(lSumStd) / lPop.size())) / (lPop.size() - 1);
  lMeasureStd.mStdError = sqrt(lMeasureStd.mStdError);
  MeasureStats::Measure lMeasureRaw;
  lMeasureRaw.mAverage  = lSumRaw / lPop.size();
  lMeasureRaw.mStdError = (lPow2SumRaw - (Beagle_Pow2M(lSumRaw) / lPop.size())) / (lPop.size() - 1);
  lMeasureRaw.mStdError = sqrt(lMeasureRaw.mStdError);
  MeasureStats::Measure lMeasureHit;
  lMeasureHit.mAverage  = lSumHit / lPop.size();
  lMeasureHit.mStdError = (lPow2SumHit - (Beagle_Pow2M(lSumHit) / lPop.size())) / (lPop.size() - 1);
  lMeasureHit.mStdError = sqrt(lMeasureHit.mStdError);
  const GP::KozaFitness::Handle lMaxFit =
    castHandleT<GP::KozaFitness>(lPop[lPop.size() - 1]->getFitness());
  lMeasureNrm.mMaximum = lMaxFit->getNormalizedFitness();
  lMeasureAdj.mMaximum = lMaxFit->getAdjustedFitness();
  lMeasureStd.mMaximum = lMaxFit->getStandardizedFitness();
  lMeasureRaw.mMaximum = lMaxFit->getRawFitness();
  lMeasureHit.mMaximum = float(lMaxFit->getHits());
  const GP::KozaFitness::Handle l3rdQrtFit = castHandleT<GP::KozaFitness>(
    lPop[(unsigned int)(0.75 * float(lPop.size())) - 1]->getFitness());
  lMeasureNrm.m3rdQrt = l3rdQrtFit->getNormalizedFitness();
  lMeasureAdj.m3rdQrt = l3rdQrtFit->getAdjustedFitness();
  lMeasureStd.m3rdQrt = l3rdQrtFit->getStandardizedFitness();
  lMeasureRaw.m3rdQrt = l3rdQrtFit->getRawFitness();
  lMeasureHit.m3rdQrt = float(l3rdQrtFit->getHits());
  const GP::KozaFitness::Handle lMedianFit = castHandleT<GP::KozaFitness>(
    lPop[(unsigned int)(0.5 * float(lPop.size())) - 1]->getFitness());
  lMeasureNrm.mMedian = lMedianFit->getNormalizedFitness();
  lMeasureAdj.mMedian = lMedianFit->getAdjustedFitness();
  lMeasureStd.mMedian = lMedianFit->getStandardizedFitness();
  lMeasureRaw.mMedian = lMedianFit->getRawFitness();
  lMeasureHit.mMedian = float(lMedianFit->getHits());
  const GP::KozaFitness::Handle l1stQrtFit = castHandleT<GP::KozaFitness>(
    lPop[(unsigned int)(0.25 * float(lPop.size())) - 1]->getFitness());
  lMeasureNrm.m1stQrt = l1stQrtFit->getNormalizedFitness();
  lMeasureAdj.m1stQrt = l1stQrtFit->getAdjustedFitness();
  lMeasureStd.m1stQrt = l1stQrtFit->getStandardizedFitness();
  lMeasureRaw.m1stQrt = l1stQrtFit->getRawFitness();
  lMeasureHit.m1stQrt = float(l1stQrtFit->getHits());
  const GP::KozaFitness::Handle lMinFit = castHandleT<GP::KozaFitness>(lPop[0]->getFitness());
  lMeasureNrm.mMinimum = lMinFit->getNormalizedFitness();
  lMeasureAdj.mMinimum = lMinFit->getAdjustedFitness();
  lMeasureStd.mMinimum = lMinFit->getStandardizedFitness();
  lMeasureRaw.mMinimum = lMinFit->getRawFitness();
  lMeasureHit.mMinimum = float(lMinFit->getHits());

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
  ioIS.extractStartTag("Fitness");
  std::string lTypeStr;
  bool lTypePresent = ioIS.extractAttribute("type", lTypeStr);
  if(lTypePresent==false)
    throw Beagle_IOExceptionM(ioIS, "Fitness type attribute is not present!");
  if(lTypeStr != "koza")
    throw Beagle_IOExceptionM(ioIS, "SimpleFitness: Type of fitness mismatch!");
  ioIS.extractStartTag("Normalized");
  ioIS >> mNormalizedFitness;
  ioIS.extractEndTag();
  ioIS.extractStartTag("Adjusted");
  ioIS >> mAdjustedFitness;
  ioIS.extractEndTag();
  ioIS.extractStartTag("Standardized");
  ioIS >> mStandardizedFitness;
  ioIS.extractEndTag();
  ioIS.extractStartTag("Raw");
  ioIS >> mRawFitness;
  ioIS.extractEndTag();
  ioIS.extractStartTag("Hits");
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
#ifdef HAVE_ISFINITE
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
  mHits = inHits;
#else // HAVE_ISFINITE
  if(inNormalizedFitness > 0.) mNormalizedFitness = inNormalizedFitness;
  else mNormalizedFitness = 0.;
  if(inAdjustedFitness > 0.) mAdjustedFitness = inAdjustedFitness;
  else mAdjustedFitness = 0.;
  if(inStandardizedFitness > 0.) mStandardizedFitness = inStandardizedFitness;
  else mStandardizedFitness = 0.;
  if(inRawFitness > 0.) mRawFitness = inRawFitness;
  else mRawFitness = 0.;
  mHits = inHits;
#endif // HAVE_ISFINITE
  setValid();
}


/*!
 *  \brief Write a Koza's fitness into a Beagle output stream.
 *  \param ioOS Stream to use to write the fitness values.
 */
void GP::KozaFitness::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Fitness");
  ioOS.insertAttribute("type", "koza");
  ioOS.insertStartTag("Normalized");
  ioOS << mNormalizedFitness;
  ioOS.insertEndTag();
  ioOS.insertStartTag("Adjusted");
  ioOS << mAdjustedFitness;
  ioOS.insertEndTag();
  ioOS.insertStartTag("Standardized");
  ioOS << mStandardizedFitness;
  ioOS.insertEndTag();
  ioOS.insertStartTag("Raw");
  ioOS << mRawFitness;
  ioOS.insertEndTag();
  ioOS.insertStartTag("Hits");
  ioOS << mHits;
  ioOS.insertEndTag();
  ioOS.insertEndTag();
}

