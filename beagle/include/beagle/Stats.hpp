/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    Stats.hpp
 *  \brief   Definition of statistiques classes.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    January 29, 2002
 *
 *  $Id: Stats.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Stats_hpp
#define Beagle_Stats_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Bag.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/UnifBagAllocT.hpp"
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

  // Nested standard Beagle Object types
  //! MeasureStats allocator type.
  typedef AllocatorT<MeasureStats,Object::Alloc>
          Alloc;
  //! MeasureStats handle type.
  typedef PointerT<MeasureStats,Object::Handle>
          Handle;
  //! MeasureStats mixed bag type.
  typedef BagT<MeasureStats,Object::MixedBag>
          MixedBag;
  //! MeasureStats uniform bag type.
  typedef UniformBagT<MeasureStats,Object::UnifBag>
          UnifBag;

           MeasureStats();
  explicit MeasureStats(std::string    inTag,
                        unsigned int   inGeneration,
                        unsigned int   inPopSize,
                        const Measure& inMeasure);
  virtual ~MeasureStats() { }   //!< \brief Destructor.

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


/*!
 *  \brief Generationnal statistics measures (a bag of statistics measure).
 */
typedef MeasureStats::UnifBag GenerationStats;


/*!
 *  \brief Population statistics (a bag of generationnal statistics measures).
 */
typedef GenerationStats::UnifBag PopulationStats;


}

#endif // Beagle_Stats_hpp
