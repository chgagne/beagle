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
 *  \file   beagle/src/DisplayStatsOp.cpp
 *  \brief  Source code of class DisplayStatsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2002/11/20 17:19:46 $
 */

#include <cmath>

#include "beagle/DisplayStatsOp.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/Deme.hpp"
#include "beagle/GenerationStats.hpp"

using namespace Beagle;


/*!
 *  \brief Construct stats displayer operator.
 *  \param inOStream Stream in which stats are displayed.
 *  \param inName Name of the operator.
 */
DisplayStatsOp::DisplayStatsOp(std::ostream& inOStream,
                               std::string inName) :
  Operator(inName),
  mPopSize(NULL),
  mOStream(inOStream)
{ }


/*!
 *  \brief Display a generationnal stats tableau footer.
 *  \param ioOS Output stream in which the stats are written.
 */
void DisplayStatsOp::displayFooter(std::ostream& ioOS) const
{
  std::string lStrTmp(80, '-');
  ioOS << lStrTmp << std::endl << std::endl << std::flush;
}


/*!
 *  \brief Display a generationnal stats tableau footer.
 *  \param inGeneration Generation number of the actual stats.
 *  \param ioOS Output stream in which the stats are written.
 */
void DisplayStatsOp::displayHeader(unsigned int inGeneration, std::ostream& ioOS) const
{
  std::string lGenString = uint2str(inGeneration);
  std::string lHeader(32 - (lGenString.size()/2), '>');
  lHeader += "  GENERATION: ";
  lHeader += lGenString;
  lHeader += "  " ;
  std::string lFiller(32 - (lGenString.size()/2) - (lGenString.size()%2), '<');
  lHeader += lFiller;
  ioOS << lHeader << std::endl;
  ioOS << "| ## Fits |  Average   StdError | Maximum  3rdQuart  Median  1stQuart  Minimum |";
  //      "| 00 Hits | 0.1234567 0.1234567 | 0.123456 0.123456 0.123456 0.123456 0.123456 |"
  ioOS << std::endl << std::flush;
}


/*!
 *  \brief Display actual deme/generation stats entry.
 *  \param inStatsTag Actual deme tag.
 *  \param inGenStats actual deme/generation stats entry value.
 *  \param ioOS Output stream in which the stats are written.
 */
void DisplayStatsOp::displayStats(std::string inStatsTag,
                                  const GenerationStats& inGenStats,
                                  std::ostream& ioOS) const
{
  inStatsTag.resize(2, ' ');
  for(unsigned int i=0; i<inGenStats.size(); i++) {
    std::string lTag = inGenStats[i]->getTag();
    if(lTag.size()<4) {
      std::string lBlank(4-lTag.size(),' ');
      lTag = lBlank + lTag;
    }
    else if(lTag.size()>4) lTag.resize(4);
    ioOS << "| " << inStatsTag << " " << lTag << " | ";
    std::string lAverString = dbl2str(inGenStats[i]->getMeasure().mAverage, 9);
    ioOS << lAverString << " ";
    std::string lStdErrString = dbl2str(inGenStats[i]->getMeasure().mStdError, 9);
    ioOS << lStdErrString << " | ";
    std::string lMaxString = dbl2str(inGenStats[i]->getMeasure().mMaximum, 8);
    ioOS << lMaxString << " ";
    std::string l3rdQrtString = dbl2str(inGenStats[i]->getMeasure().m3rdQrt, 8);
    ioOS << l3rdQrtString << " ";
    std::string lMedian = dbl2str(inGenStats[i]->getMeasure().mMedian, 8);
    ioOS << lMedian << " ";
    std::string l1stQrtString = dbl2str(inGenStats[i]->getMeasure().m1stQrt, 8);
    ioOS << l1stQrtString << " ";
    std::string lMinimum = dbl2str(inGenStats[i]->getMeasure().mMinimum, 8);
    ioOS << lMinimum << " |";
    ioOS << std::endl;
  }
  ioOS << std::flush;
}


/*!
 *  \brief Display actual vivarium/generation stats.
 *  \param inVivarium Vivarium of the evolution.
 *  \param ioOS Output stream in which the stats are written.
 */
void DisplayStatsOp::displayVivaStats(const Vivarium& inVivarium, std::ostream& ioOS) const
{
  Beagle_AssertM(inVivarium.size() > 0);
  Beagle_AssertM(inVivarium[0]->getStats().size() > 0);

  const GenerationStats& lFirstGenStats =
    *inVivarium[0]->getStats()[inVivarium[0]->getStats().size()-1];

  for(unsigned int i=0; i<lFirstGenStats.size(); i++) {
    const MeasureStats& lFirstStats = *lFirstGenStats[i];

    std::string lTag  = lFirstStats.getTag();
    float lSumFitA    = lFirstStats.getMeasure().mAverage * lFirstStats.getPopSize();
    float lTmpVar1A   = Beagle_Pow2M(lSumFitA) / lFirstStats.getPopSize();
    float lTmpVar2A   = Beagle_Pow2M(lFirstStats.getMeasure().mStdError) *
                          (lFirstStats.getPopSize() - 1);

    float lSumXi          = lSumFitA;
    float lSumXiPow2      = lTmpVar1A + lTmpVar2A;
    unsigned int lPopSize = lFirstStats.getPopSize();
    float lMax            = lFirstStats.getMeasure().mMaximum;
    float lMin            = lFirstStats.getMeasure().mMinimum;

    for(unsigned int j=1; j<inVivarium.size(); j++) {
      const GenerationStats& lActualGenStats =
       *inVivarium[j]->getStats()[inVivarium[j]->getStats().size()-1];
      Beagle_AssertM(lFirstGenStats.size() == lActualGenStats.size());
      const MeasureStats& lActualStats = *lActualGenStats[i];
      float lSumFitB  = lActualStats.getMeasure().mAverage * lActualStats.getPopSize();
      float lTmpVar1B = Beagle_Pow2M(lSumFitB) / lActualStats.getPopSize();
      float lTmpVar2B = Beagle_Pow2M(lActualStats.getMeasure().mStdError) *
                          (lActualStats.getPopSize() - 1);

      lSumXi     += lSumFitB;
      lSumXiPow2 += lTmpVar1B + lTmpVar2B;
      lPopSize   += lActualStats.getPopSize();
      lMax       =  Beagle_MaxM(lMax, lActualStats.getMeasure().mMaximum);
      lMin       =  Beagle_MinM(lMin, lActualStats.getMeasure().mMinimum);
    }

    float lAverage  = lSumXi / lPopSize;
    float lVariance = lSumXiPow2 - (Beagle_Pow2M(lAverage*lPopSize) / lPopSize);
    float lStdError = sqrt(lVariance / (lPopSize - 1));

    if(lTag.size()<4) {
      std::string lBlank(4-lTag.size(),' ');
      lTag = lBlank + lTag;
    }
    else if(lTag.size()>4) lTag.resize(4);
    ioOS << "| VV " << lTag << " | ";
    std::string lAverString = dbl2str(lAverage, 9);
    ioOS << lAverString << " ";
    std::string lStdErrString = dbl2str(lStdError, 9);
    ioOS << lStdErrString << " | ";
    std::string lMaxString = dbl2str(lMax, 8);
    ioOS << lMaxString << " -------- -------- -------- ";
    std::string lMinimum = dbl2str(lMin, 8);
    ioOS << lMinimum << " |";
    ioOS << std::endl;
  }

  ioOS << std::flush;
}


/*!
 *  \brief Initialize the display statistics operator.
 *  \param ioSystem Reference to the system to use for the initialization.
 */
void DisplayStatsOp::initialize(System& ioSystem)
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
 *  \brief Display actual deme statistics.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void DisplayStatsOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(ioContext.getDemeIndex() == 0) displayHeader(ioContext.getGeneration(), mOStream);
  std::string lDemeTag;
  lDemeTag += ((ioContext.getDemeIndex() / 10) % 10) + '0';
  lDemeTag += (ioContext.getDemeIndex() % 10) + '0';
  displayStats(lDemeTag, *ioDeme.getStats()[ioDeme.getStats().size()-1], mOStream);
  if(ioContext.getDemeIndex() == (mPopSize->size()-1)) {
    displayVivaStats(ioContext.getVivarium(), mOStream);
    displayFooter(mOStream);
  }
}


