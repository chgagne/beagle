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
 *  \file   beagle/src/Stats.cpp
 *  \brief  Source code of class Stats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2003/04/29 19:44:54 $
 */

#include <algorithm>

#include "beagle/castObjectT.hpp"
#include "beagle/IOException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/Stats.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new stats measure.
 *  \param inId Measure id.
 *  \param inAvg Average of the measure.
 *  \param inStd Standard deviation of the measure.
 *  \param inMax Maximum measure.
 *  \param inMin Minimum measure.
 */
Measure::Measure(std::string inId,
                 float inAvg,
                 float inStd,
                 float inMax,
                 float inMin) :
  mId(inId),
  mAvg(inAvg),
  mStd(inStd),
  mMax(inMax),
  mMin(inMin)
{ }


/*!
 *  \brief Construct new stats.
 *  \param inId Stats id.
 *  \param inGeneration Generation value.
 *  \param inProcessed Number of individuals processed in the generation.
 *  \param inTotalProcessed Total number of individuals processed in the evolution.
 *  \param inPopSize Population size value.
 *  \param inValid If the stats are valid or not.
 */
Stats::Stats(std::string  inId,
             unsigned int inGeneration,
             unsigned int inProcessed,
             unsigned int inTotalProcessed,
             unsigned int inPopSize,
             bool         inValid) :
  mId(inId),
  mGeneration(inGeneration),
  mProcessed(inProcessed),
  mTotalProcessed(inTotalProcessed),
  mPopSize(inPopSize),
  mValid(inValid)
{ }


/*!
 *  \brief Read stats from a Beagle XML stream.
 *  \param ioIS Input stream to read stats from.
 */
void Stats::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Stats");
  std::string lValidStr;
  bool lValidPresent = ioIS.extractAttribute("valid", lValidStr);
  if(lValidPresent && (lValidStr == "no")) mValid = false;
  else {
    mValid = true;

    bool lIdPresent = ioIS.extractAttribute("id", mId);
    if(!lIdPresent) mId = "";

    std::string lGenStr;
    bool lGenPresent = ioIS.extractAttribute("generation", lGenStr);
    if(lGenPresent) mGeneration = str2uint(lGenStr);
    else mGeneration = 0;
    
    std::string lPopSizeStr;
    bool lPopSizePresent = ioIS.extractAttribute("popsize", lPopSizeStr);
    if(lPopSizePresent) mPopSize = str2uint(lPopSizeStr);
    else mPopSize = 0;
                                    
    std::string lSizeStr;
    bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
    if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of stats attribute is not present!");
    resize(str2uint(lSizeStr));
  }

  ioIS.extractStartTag("Processed");
  ioIS >> mProcessed;
  ioIS.extractEndTag();
  ioIS.extractStartTag("TotalProcessed");
  ioIS >> mTotalProcessed;
  ioIS.extractEndTag();
    
  if(mValid) {
    for(unsigned int i=0; i<size(); ++i) {
      ioIS.extractStartTag("Measure");
      bool lMeasureIdPresent = ioIS.extractAttribute("id", (*this)[i].mId);
      if(!lMeasureIdPresent) (*this)[i].mId = "";
      ioIS.extractStartTag("Avg");
      ioIS >> (*this)[i].mAvg;
      ioIS.extractEndTag();
      ioIS.extractStartTag("Std");
      ioIS >> (*this)[i].mStd;
      ioIS.extractEndTag();
      ioIS.extractStartTag("Max");
      ioIS >> (*this)[i].mMax;
      ioIS.extractEndTag();
      ioIS.extractStartTag("Min");
      ioIS >> (*this)[i].mMin;
      ioIS.extractEndTag();
      ioIS.extractEndTag();
    }
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Write a stats into a Beagle XML stream.
 *  \param ioOS Output stream to write the stats into.
 */
void Stats::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Stats");
  if(mValid) {
    if(mId.empty()==false) ioOS.insertAttribute("id", mId);
    ioOS.insertAttribute("generation", uint2str(mGeneration));
    ioOS.insertAttribute("popsize", uint2str(mPopSize));
    ioOS.insertAttribute("size", uint2str(size()));
  }
  else ioOS.insertAttribute("valid", "no");

  ioOS.insertStartTag("Processed");
  ioOS << mProcessed;
  ioOS.insertEndTag();
  ioOS.insertStartTag("TotalProcessed");
  ioOS << mTotalProcessed;
  ioOS.insertEndTag();

  if(mValid) {
    for(unsigned int i=0; i<size(); ++i) {
      ioOS.insertStartTag("Measure");
      if((*this)[i].mId.empty()==false) ioOS.insertAttribute("id", (*this)[i].mId);
      ioOS.insertStartTag("Avg");
      ioOS << dbl2str((*this)[i].mAvg,10);
      ioOS.insertEndTag();
      ioOS.insertStartTag("Std");
      ioOS << dbl2str((*this)[i].mStd,10);
      ioOS.insertEndTag();
      ioOS.insertStartTag("Max");
      ioOS << dbl2str((*this)[i].mMax,10);
      ioOS.insertEndTag();
      ioOS.insertStartTag("Min");
      ioOS << dbl2str((*this)[i].mMin,10);
      ioOS.insertEndTag();
      ioOS.insertEndTag();
    }
  }
  ioOS.insertEndTag();
}

