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
 *  \file   beagle/GP/src/FitnessKoza.cpp
 *  \brief  Source code of class FitnessKoza.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.36 $
 *  $Date: 2003/04/29 20:33:58 $
 */

#include <cmath>
#include <algorithm>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"

#include "beagle/Fitness.hpp"
#include "beagle/GP/FitnessKoza.hpp"
#include "beagle/Deme.hpp"
#include "beagle/GP/Deme.hpp"
#include "beagle/Context.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/IsLessPointerPredicate.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Default construct a Koza's fitness object.
 */
GP::FitnessKoza::FitnessKoza() :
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
GP::FitnessKoza::FitnessKoza(float inNormalizedFitness,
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
 *  \param ioDeme Deme to evalute the statistics.
 *  \param ioContext Context of the evolution.
 *  \return Handle to a generationnal statistics of the given deme.
 */
void GP::FitnessKoza::calculateStats(Beagle::Deme& ioDeme, Beagle::Context& ioContext) const
{
  Beagle_AssertM(ioDeme.size() > 0);

  const GP::Deme&    lGPDeme    = castObjectT<const GP::Deme&>(ioDeme);
  const GP::Context& lGPContext = castObjectT<const GP::Context&>(ioContext);
  const GP::FitnessKoza::Handle lFirstIndivFitness =
    castHandleT<GP::FitnessKoza>(lGPDeme[0]->getFitness());
  double lSumNrm         = (double)lFirstIndivFitness->getNormalizedFitness();
  double lPow2SumNrm     = pow2Of<double>(lSumNrm);
  float  lMaxNrm         = lFirstIndivFitness->getNormalizedFitness();
  float  lMinNrm         = lFirstIndivFitness->getNormalizedFitness();
  double lSumAdj         = (double)lFirstIndivFitness->getAdjustedFitness();
  double lPow2SumAdj     = pow2Of<double>(lSumAdj);
  float  lMaxAdj         = lFirstIndivFitness->getAdjustedFitness();
  float  lMinAdj         = lFirstIndivFitness->getAdjustedFitness();
  double lSumStd         = (double)lFirstIndivFitness->getStandardizedFitness();
  double lPow2SumStd     = pow2Of<double>(lSumStd);
  float  lMaxStd         = (double)lFirstIndivFitness->getStandardizedFitness();
  float  lMinStd         = lFirstIndivFitness->getStandardizedFitness();
  double lSumRaw         = lFirstIndivFitness->getRawFitness();
  double lPow2SumRaw     = pow2Of<double>(lSumRaw);
  float  lMaxRaw         = (double)lFirstIndivFitness->getRawFitness();
  float  lMinRaw         = lFirstIndivFitness->getRawFitness();
  double lSumHit         = lFirstIndivFitness->getHits();
  double lPow2SumHit     = pow2Of<double>(lSumHit);
  unsigned int lMaxHit   = lFirstIndivFitness->getHits();
  unsigned int lMinHit   = lFirstIndivFitness->getHits();

  unsigned int lMaxDepth = lGPDeme[0]->getMaxTreeDepth();
  unsigned int lMinDepth = lMaxDepth;
  double lSumDepth       = (double)lMaxDepth;
  double lPow2SumDepth   = pow2Of<double>(lSumDepth);
  unsigned int lMaxSize  = lGPDeme[0]->getTotalNodes();
  unsigned int lMinSize  = lMaxSize;
  double lSumSize        = (double)lMaxSize;
  double lPow2SumSize    = pow2Of<double>(lSumSize);  

  for(unsigned int i=1; i<lGPDeme.size(); i++) {
    const GP::FitnessKoza::Handle lIndivFitness =
      castHandleT<GP::FitnessKoza>(lGPDeme[i]->getFitness());
    lSumNrm     += (double)lIndivFitness->getNormalizedFitness();
    lPow2SumNrm += pow2Of<double>((double)lIndivFitness->getNormalizedFitness());
    lSumAdj     += (double)lIndivFitness->getAdjustedFitness();
    lPow2SumAdj += pow2Of<double>((double)lIndivFitness->getAdjustedFitness());
    lSumStd     += (double)lIndivFitness->getStandardizedFitness();
    lPow2SumStd += pow2Of<double>(lIndivFitness->getStandardizedFitness());
    lSumRaw     += (double)lIndivFitness->getRawFitness();
    lPow2SumRaw += pow2Of<double>((double)lIndivFitness->getRawFitness());
    lSumHit     += (double)lIndivFitness->getHits();
    lPow2SumHit += pow2Of<double>((double)lIndivFitness->getHits());
    if(lIndivFitness->getNormalizedFitness() > lMaxNrm) {
      lMaxNrm = lIndivFitness->getNormalizedFitness();
      lMaxAdj = lIndivFitness->getAdjustedFitness();
      lMaxStd = lIndivFitness->getStandardizedFitness();
      lMaxRaw = lIndivFitness->getRawFitness();
      lMaxHit = lIndivFitness->getHits();
    }
    if(lIndivFitness->getNormalizedFitness() < lMinNrm) {
      lMinNrm = lIndivFitness->getNormalizedFitness();
      lMinAdj = lIndivFitness->getAdjustedFitness();
      lMinStd = lIndivFitness->getStandardizedFitness();
      lMinRaw = lIndivFitness->getRawFitness();
      lMinHit = lIndivFitness->getHits();
    }

    unsigned int lTmpDepth = lGPDeme[i]->getMaxTreeDepth();
    lSumDepth     += (double)lTmpDepth;
    lPow2SumDepth += pow2Of<double>((double)lTmpDepth);
    lMaxDepth     =  maxOf(lMaxDepth, lTmpDepth);
    lMinDepth     =  minOf(lMinDepth, lTmpDepth);

    unsigned int lTmpSize = lGPDeme[i]->getTotalNodes();
    lSumSize     += (double)lTmpSize;
    lPow2SumSize += pow2Of<double>((double)lTmpSize);
    lMaxSize     =  maxOf(lMaxSize, lTmpSize);
    lMinSize     =  minOf(lMinSize, lTmpSize);
  }

  float lNrmAverage  = (float)(lSumNrm / lGPDeme.size());
  float lNrmStdError = 
    (float)(lPow2SumNrm - (pow2Of<double>(lSumNrm) / lGPDeme.size())) / (lGPDeme.size() - 1);
  lNrmStdError       = sqrt(lNrmStdError);
  
  float lAdjAverage  = (float)(lSumAdj / lGPDeme.size());
  float lAdjStdError = 
    (float)(lPow2SumAdj - (pow2Of<double>(lSumAdj) / lGPDeme.size())) / (lGPDeme.size() - 1);
  lAdjStdError       = sqrt(lAdjStdError);

  float lStdAverage  = (float)(lSumStd / lGPDeme.size());
  float lStdStdError = 
    (float)(lPow2SumStd - (pow2Of<double>(lSumStd) / lGPDeme.size())) / (lGPDeme.size() - 1);
  lStdStdError       = sqrt(lStdStdError);

  float lRawAverage  = (float)(lSumRaw / lGPDeme.size());
  float lRawStdError = 
    (float)(lPow2SumRaw - (pow2Of<double>(lSumRaw) / lGPDeme.size())) / (lGPDeme.size() - 1);
  lRawStdError       = sqrt(lRawStdError);

  float lHitAverage  = (float)(lSumHit / lGPDeme.size());
  float lHitStdError =
    (float)(lPow2SumHit - (pow2Of<double>(lSumHit) / lGPDeme.size())) / (lGPDeme.size() - 1);
  lHitStdError       = sqrt(lHitStdError);

  float lDepthAverage  = (float)(lSumDepth / lGPDeme.size());
  float lDepthStdError =
    (float)(lPow2SumDepth - (pow2Of<double>(lSumDepth) / lGPDeme.size())) / (lGPDeme.size() - 1);
  lDepthStdError       = sqrt(lDepthStdError);

  float lSizeAverage  = (float)(lSumSize / lGPDeme.size());
  float lSizeStdError =
    (float)(lPow2SumSize - (pow2Of<double>(lSumSize) / lGPDeme.size())) / (lGPDeme.size() - 1);
  lSizeStdError       = sqrt(lSizeStdError);  

  Stats& lStats = *ioDeme.getStats();
  lStats.setGenerationValues(std::string("deme")+uint2str(ioContext.getDemeIndex()+1),
                             ioContext.getGeneration(),
                             ioDeme.size(),
                             true);
  
  lStats.resize(7);
  lStats[0].mId = "normalized";
  lStats[0].mAvg = lNrmAverage;
  lStats[0].mStd = lNrmStdError;
  lStats[0].mMax = lMaxNrm;
  lStats[0].mMin = lMinNrm;

  lStats[1].mId = "adjusted";
  lStats[1].mAvg = lAdjAverage;
  lStats[1].mStd = lAdjStdError;
  lStats[1].mMax = lMaxAdj;
  lStats[1].mMin = lMinAdj;

  lStats[2].mId = "standardized";
  lStats[2].mAvg = lStdAverage;
  lStats[2].mStd = lStdStdError;
  lStats[2].mMax = lMaxStd;
  lStats[2].mMin = lMinStd;

  lStats[3].mId = "raw";
  lStats[3].mAvg = lRawAverage;
  lStats[3].mStd = lRawStdError;
  lStats[3].mMax = lMaxRaw;
  lStats[3].mMin = lMinRaw;

  lStats[4].mId = "hits";
  lStats[4].mAvg = lHitAverage;
  lStats[4].mStd = lHitStdError;
  lStats[4].mMax = (float)lMaxHit;
  lStats[4].mMin = (float)lMinHit;

  lStats[5].mId = "treedepth";
  lStats[5].mAvg = lDepthAverage;
  lStats[5].mStd = lDepthStdError;
  lStats[5].mMax = (float)lMaxDepth;
  lStats[5].mMin = (float)lMinDepth;

  lStats[6].mId = "treesize";
  lStats[6].mAvg = lSizeAverage;
  lStats[6].mStd = lSizeStdError;
  lStats[6].mMax = (float)lMaxSize;
  lStats[6].mMin = (float)lMinSize;
}


/*!
 *  \brief Test equality of two Koza's fitness measure, using the normalized fitness.
 *  \param inRightObj Right measure to compare.
 *  \return True if the normalized fitness are equal, false if not.
 */
bool GP::FitnessKoza::isEqual(const Object& inRightObj) const
{
  const GP::FitnessKoza& lRightFitness = castObjectT<const GP::FitnessKoza&>(inRightObj);
  return mNormalizedFitness == lRightFitness.mNormalizedFitness;
}


/*!
 *  \brief Test order of two Koza's fitness measure, using the normalized fitness.
 *  \param inRightObj Right measure to compare.
 *  \return True if the actual normalized fitness is less from the right one, false if not.
 */
bool GP::FitnessKoza::isLess(const Object& inRightObj) const
{
  const GP::FitnessKoza& lRightFitness = castObjectT<const GP::FitnessKoza&>(inRightObj);
  return mNormalizedFitness < lRightFitness.mNormalizedFitness;
}


/*!
 *  \brief Read a Koza's fitness from a Beagle input stream.
 *  \param ioIS Stream to use to read the fitness values.
 */
void GP::FitnessKoza::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Fitness");
  std::string lTypeStr;
  bool lTypePresent = ioIS.extractAttribute("type", lTypeStr);
  if(lTypePresent==false)
    throw Beagle_IOExceptionM(ioIS, "Fitness type attribute is not present!");
  if(lTypeStr != "koza")
    throw Beagle_IOExceptionM(ioIS, "FitnessKoza: Type of fitness mismatch!");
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
void GP::FitnessKoza::setFitness(float inNormalizedFitness,
                                 float inAdjustedFitness,
                                 float inStandardizedFitness,
                                 float inRawFitness,
                                 unsigned int inHits)
{
  if(isFinite(inNormalizedFitness) && (inNormalizedFitness > 0.))
    mNormalizedFitness = inNormalizedFitness;
  else mNormalizedFitness = 0.;
  if(isFinite(inAdjustedFitness) && (inAdjustedFitness > 0.))
    mAdjustedFitness = inAdjustedFitness;
  else mAdjustedFitness = 0.;
  if(isFinite(inStandardizedFitness) && (inStandardizedFitness > 0.))
    mStandardizedFitness = inStandardizedFitness;
  else mStandardizedFitness = 0.;
  if(isFinite(inRawFitness) && (inRawFitness > 0.))
    mRawFitness = inRawFitness;
  else mRawFitness = 0.;
  mHits = inHits;
  setValid();
}


/*!
 *  \brief Write a Koza's fitness into a Beagle output stream.
 *  \param ioOS Stream to use to write the fitness values.
 */
void GP::FitnessKoza::write(OutputStream& ioOS) const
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

