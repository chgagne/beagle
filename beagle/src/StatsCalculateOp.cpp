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
 *  \file   beagle/src/StatsCalculateOp.cpp
 *  \brief  Source code of class StatsCalculateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.28 $
 *  $Date: 2003/05/28 14:15:37 $
 */

#include <cmath>
#include <sstream>
 
#include "beagle/StatsCalculateOp.hpp"
#include "beagle/Stats.hpp"
#include "beagle/Deme.hpp"
#include "beagle/PipedOutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a calculate stats operator.
 *  \param inName Name of the operator.
 */
StatsCalculateOp::StatsCalculateOp(std::string inName) :
  Operator(inName),
  mPopSize(NULL)
{ }


/*!
 *  \brief  Calculate statistics of a given vivarium.
 *  \param  ioVivarium Vivarium to evaluate the statistics.
 *  \param  ioContext Context of the evolution.
 */
void StatsCalculateOp::calculateStats(Vivarium& ioVivarium, Context& ioContext) const
{
  Beagle_AssertM(ioVivarium.size() > 0);
  Beagle_AssertM(ioVivarium[0]->getStats()->size() > 0);

  unsigned int lPopSize = 0;
  for(unsigned int i=0; i<ioVivarium.size(); ++i) {
    if(ioVivarium[i]->getStats()->isValid() == false) {
      unsigned int lOldDemeIndex  = ioContext.getDemeIndex();
      Deme::Handle lOldDemeHandle = ioContext.getDemeHandle();
      ioContext.setDemeIndex(i);
      ioContext.setDemeHandle(ioVivarium[i]);  
      (*ioVivarium[i])[0]->getFitness()->calculateStats(*ioVivarium[i], ioContext);
      ioVivarium[i]->getStats()->setValid();
      ioContext.setDemeHandle(lOldDemeHandle);
      ioContext.setDemeIndex(lOldDemeIndex);
    }
    lPopSize += ioVivarium[i]->getStats()->getPopSize();
  }
  ioVivarium.getStats()->setGenerationValues("vivarium", ioContext.getGeneration(), lPopSize, true);
   
  ioVivarium.getStats()->resize(ioVivarium[0]->getStats()->size());
  for(unsigned int i=0; i<ioVivarium.getStats()->size(); ++i) {
    float lSumXi     = 0.0;
    float lSumXiPow2 = 0.0;
    float lMax       = (*ioVivarium[0]->getStats())[i].mMax;
    float lMin       = (*ioVivarium[0]->getStats())[i].mMin;
    
    for(unsigned int j=0; j<ioVivarium.size(); ++j) {
      Beagle_AssertM(ioVivarium.getStats()->size() == ioVivarium[j]->getStats()->size());
      const Measure& lMeasure  = (*ioVivarium[j]->getStats())[i];
      unsigned int   lDemeSize = ioVivarium[j]->getStats()->getPopSize();
      float lSumFit  =  lMeasure.mAvg * lDemeSize;
      float lTmpVar1 =  pow2Of<float>(lSumFit) / lDemeSize;
      float lTmpVar2 =  pow2Of<float>(lMeasure.mStd) * (lDemeSize-1);
      lSumXi         += lSumFit;
      lSumXiPow2     += lTmpVar1 + lTmpVar2;
      lMax           =  maxOf<float>(lMax, lMeasure.mMax);
      lMin           =  minOf<float>(lMin, lMeasure.mMin);
    }

    float lAverage  = lSumXi / lPopSize;
    float lVariance =
      lSumXiPow2 - (pow2Of<float>(lAverage*((float)lPopSize)) / ((float)lPopSize));
    float lStdError = std::sqrt(lVariance / (lPopSize - 1));

    (*ioVivarium.getStats())[i].mId  = (*ioVivarium[0]->getStats())[i].mId;
    (*ioVivarium.getStats())[i].mAvg = lAverage;
    (*ioVivarium.getStats())[i].mStd = lStdError;
    (*ioVivarium.getStats())[i].mMax = lMax;
    (*ioVivarium.getStats())[i].mMin = lMin;
  }
}

                                      
/*!
 *  \brief Initialize the calculate statistics operator.
 *  \param ioSystem Reference to the system to use for the initialization.
 */
void StatsCalculateOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ec.pop.size")) {
    mPopSize = castHandleT<IntegerVector>(ioSystem.getRegister().getEntry("ec.pop.size"));
  } else {
    mPopSize = new IntegerVector(1,100);
    std::string lLongDescrip("Number of demes and size of each deme of the population. ");
    lLongDescrip += "The format of an IntegerVector is S1/S2/.../Sn, where Si is the ith value. ";
    lLongDescrip += "The size of the IntegerVector is the number of demes present in the ";
    lLongDescrip += "vivarium, while each value of the vector is the size of the corresponding ";
    lLongDescrip += "deme.";
    Register::Description lDescription(
      "Vivarium and demes sizes",
      "IntegerVector",
      "100",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ec.pop.size", mPopSize, lDescription);
  }
}


/*!
 *  \brief Calculate the statistics of the current deme/generation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void StatsCalculateOp::operate(Deme& ioDeme, Context& ioContext)
{
  Beagle_AssertM(ioDeme.size() > 0);

  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "stats", "Beagle::StatsCalculateOp",
    std::string("Calculating stats for the ")+
    uint2ordinal(ioContext.getDemeIndex()+1)+" deme"
  );

  if(ioDeme.getStats()->isValid() == false) {
    ioDeme[0]->getFitness()->calculateStats(ioDeme, ioContext);
    ioDeme.getStats()->setValid();
  }
  Beagle_LogObjectM(
    ioContext.getSystem().getLogger(),
    Logger::eStats,
    "stats", "Beagle::StatsCalculateOp",
    *ioDeme.getStats()
  );

  if(ioContext.getDemeIndex() == (mPopSize->size()-1)) {
    Beagle_LogTraceM(
      ioContext.getSystem().getLogger(),
      "stats", "Beagle::StatsCalculateOp",
      "Calculating stats for the vivarium"
    );
    calculateStats(ioContext.getVivarium(), ioContext);
    Beagle_LogObjectM(
      ioContext.getSystem().getLogger(),
      Logger::eStats,
      "stats", "Beagle::StatsCalculateOp",
      *ioContext.getVivarium().getStats()
    );
  }
}

