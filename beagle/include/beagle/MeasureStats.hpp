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
 *  \file   beagle/MeasureStats.hpp
 *  \brief  Definition of class MeasureStats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2003/03/19 21:21:52 $
 */

#ifndef Beagle_MeasureStats_hpp
#define Beagle_MeasureStats_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"


namespace Beagle {

/*!
 *  \brief Statistical measure of an evolution.
 */
class MeasureStats : public Object {

public:

  /*!
   *  \brief Structure containing all the statistical measures.
   */
  struct Measure {
    float mAverage;   //!< Average of the statistic measure.
    float mStdError;  //!< Standard error of the statistic measure.
    float mMaximum;   //!< Maximum of the statistic measure.
    float m3rdQrt;    //!< Third quartile of the statistic measure.
    float mMedian;    //!< Median of the statistic measure.
    float m1stQrt;    //!< First quartile of the statistic measure.
    float mMinimum;   //!< Minimum of the statistic measure.

    explicit Measure(float inAverage  = 0.0,
                     float inStdError = 0.0,
                     float inMaximum  = 0.0,
                     float in3rdQrt   = 0.0,
                     float inMedian   = 0.0,
                     float in1stQrt   = 0.0,
                     float inMinimum  = 0.0);
  };

  //! MeasureStats allocator type.
  typedef AllocatorT<MeasureStats,Object::Alloc>
          Alloc;
  //! MeasureStats handle type.
  typedef PointerT<MeasureStats,Object::Handle>
          Handle;
  //! MeasureStats bag type.
  typedef ContainerT<MeasureStats,Object::Bag>
          Bag;

           MeasureStats();
  explicit MeasureStats(std::string    inTag,
                        unsigned int   inGeneration,
                        unsigned int   inPopSize,
                        const Measure& inMeasure);
  virtual ~MeasureStats() { }

  /*!
   *  \return Tag name of the measure.
   */
  inline const std::string& getTag() const
  {
    return mTag;
  }

  /*!
   *  \return Generation of the measure.
   */
  inline unsigned int getGeneration() const
  {
    return mGeneration;
  }

  /*!
   *  \return Popsize of the measure.
   */
  inline unsigned int getPopSize() const
  {
    return mPopSize;
  }

  /*!
   *  \return Values of the measure.
   */
  inline const Measure& getMeasure() const
  {
    return mMeasure;
  }

  /*!
   *  \brief Set the tag name of the measure.
   *  \param inTag Tag name value.
   */
  inline void setTag(const std::string& inTag)
  {
    mTag = inTag;
  }

  /*!
   *  \brief Set the generation of the measure.
   *  \param inGeneration Generation value.
   */
  inline void setGeneration(unsigned int inGeneration)
  {
    mGeneration = inGeneration;
  }

  /*!
   *  \brief Set the population size of the measure.
   *  \param inPopSize Population size value.
   */
  inline void setPopSize(unsigned int inPopSize)
  {
    mPopSize = inPopSize;
  }

  /*!
   *  \brief Set the measure value.
   *  \param inMeasure Measure value.
   */
  inline void setMeasure(const Measure& inMeasure)
  {
    mMeasure = inMeasure;
  }

  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

protected:
  std::string  mTag;         //!< Tag of the measure.
  unsigned int mGeneration;  //!< Generation at which the measure had been taken.
  unsigned int mPopSize;     //!< Population size of the measure.
  Measure      mMeasure;     //!< Values of the measure.

};

}

#endif // Beagle_MeasureStats_hpp
