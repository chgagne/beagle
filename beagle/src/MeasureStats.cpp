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
 *  \file   beagle/src/MeasureStats.cpp
 *  \brief  Source code of class MeasureStats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/07/03 20:50:55 $
 */

#include <algorithm>

#include "beagle/castObjectT.hpp"
#include "beagle/IOException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/MeasureStats.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a Measure value.
 *  \param inAverage  Average value.
 *  \param inStdError Standard error value.
 *  \param inMaximum  Maximum value.
 *  \param in3rdQrt   Third quartile value.
 *  \param inMedian   Median value.
 *  \param in1stQrt   First quartile value.
 *  \param inMinimum  Minimum value.
 */
MeasureStats::Measure::Measure(
  float inAverage,
  float inStdError,
  float inMaximum,
  float in3rdQrt,
  float inMedian,
  float in1stQrt,
  float inMinimum
) :
  mAverage(inAverage),
  mStdError(inStdError),
  mMaximum(inMaximum),
  m3rdQrt(in3rdQrt),
  mMedian(inMedian),
  m1stQrt(in1stQrt),
  mMinimum(inMinimum)
{ }


/*!
 *  \brief Construct a statistics measure object.
 */
MeasureStats::MeasureStats() :
  mTag("?"),
  mGeneration(0),
  mPopSize(0)
{ }


/*!
 *  \brief Construct a statistics measure object.
 *  \param inTag Tag name of the measure.
 *  \param inGeneration Generation at which the measure had been taken.
 *  \param inPopSize Population size when the measure had been taken.
 *  \param inMeasure Values of the measure.
 */
MeasureStats::MeasureStats(
  std::string    inTag,
  unsigned int   inGeneration,
  unsigned int   inPopSize,
  const Measure& inMeasure
) :
  mTag(inTag),
  mGeneration(inGeneration),
  mPopSize(inPopSize),
  mMeasure(inMeasure)
{ }


/*!
 *  \brief  Compare equality of two statistics measures.
 *  \param  inRightObj Measure to compare to this.
 *  \return True if statistics are equals, false if not.
 */
bool MeasureStats::isEqual(const Object& inRightObj) const
{
  const MeasureStats& lRightStats = castObjectT<const MeasureStats&>(inRightObj);
  return (mTag == lRightStats.mTag) && (mGeneration == lRightStats.mGeneration);
}


/*!
 *  \brief Compare order of two measure stats.
 *  \param inRightStats Statistics to compare to this.
 *  \return True if left statistics are less that the right ones, false if not.
 */
bool MeasureStats::isLess(const Object& inRightObj) const
{
  const MeasureStats& lRightStats = castObjectT<const MeasureStats&>(inRightObj);
  if(mGeneration      < lRightStats.mGeneration) return true;
  else if(mGeneration > lRightStats.mGeneration) return false;
  else if(mTag        < lRightStats.mTag) return true;
  else if(mTag        > lRightStats.mTag) return false;
  return false;
}


/*!
 *  \brief Read a measure stats from a Beagle input stream.
 *  \param ioIS Input stream to read the measure stats from.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void MeasureStats::read(InputStream& ioIS)
{
  ioIS.extractStartTag("MeasureStats");
  bool lTagPresent = ioIS.extractAttribute("tag", mTag);
  if(!lTagPresent) throw Beagle_IOExceptionM(ioIS,"Tag of measured stats attribute is not present!");
  std::string lGenStr;
  bool lGenPresent = ioIS.extractAttribute("generation", lGenStr);
  if(!lGenPresent) throw Beagle_IOExceptionM(ioIS,"Attribute generation is not present!");
  mGeneration = str2uint(lGenStr);
  std::string lPopSizeStr;
  bool lPopSizePresent = ioIS.extractAttribute("popsize", lPopSizeStr);
  if(!lPopSizePresent) throw Beagle_IOExceptionM(ioIS,"Attribute popsize is not present!");
  mPopSize = str2uint(lPopSizeStr);

  ioIS.extractStartTag("Average");
  ioIS >> mMeasure.mAverage;
  ioIS.extractEndTag();
  ioIS.extractStartTag("StdError");
  ioIS >> mMeasure.mStdError;
  ioIS.extractEndTag();
  ioIS.extractStartTag("Maximum");
  ioIS >> mMeasure.mMaximum;
  ioIS.extractEndTag();
  ioIS.extractStartTag("3rdQuart");
  ioIS >> mMeasure.m3rdQrt;
  ioIS.extractEndTag();
  ioIS.extractStartTag("Median");
  ioIS >> mMeasure.mMedian;
  ioIS.extractEndTag();
  ioIS.extractStartTag("1stQuart");
  ioIS >> mMeasure.m1stQrt;
  ioIS.extractEndTag();
  ioIS.extractStartTag("Minimum");
  ioIS >> mMeasure.mMinimum;
  ioIS.extractEndTag();

  ioIS.extractEndTag();
}


/*!
 *  \brief Write a measure stats into a Beagle output stream.
 *  \param ioOS Output stream to write the measure to.
 *  \throw Beagle::IOException If writing into the stream problems occured.
 */
void MeasureStats::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("MeasureStats");
  ioOS.insertAttribute("tag", mTag);
  ioOS.insertAttribute("generation", uint2str(mGeneration));
  ioOS.insertAttribute("popsize", uint2str(mPopSize));

  ioOS.insertStartTag("Average");
  ioOS << mMeasure.mAverage;
  ioOS.insertEndTag();
  ioOS.insertStartTag("StdError");
  ioOS << mMeasure.mStdError;
  ioOS.insertEndTag();
  ioOS.insertStartTag("Maximum");
  ioOS << mMeasure.mMaximum;
  ioOS.insertEndTag();
  ioOS.insertStartTag("3rdQuart");
  ioOS << mMeasure.m3rdQrt;
  ioOS.insertEndTag();
  ioOS.insertStartTag("Median");
  ioOS << mMeasure.mMedian;
  ioOS.insertEndTag();
  ioOS.insertStartTag("1stQuart");
  ioOS << mMeasure.m1stQrt;
  ioOS.insertEndTag();
  ioOS.insertStartTag("Minimum");
  ioOS << mMeasure.mMinimum;
  ioOS.insertEndTag();
  ioOS.insertEndTag();
}

