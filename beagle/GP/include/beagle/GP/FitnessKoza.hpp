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
 *  \file   beagle/GP/FitnessKoza.hpp
 *  \brief  Definition of the class GP/FitnessKoza.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.19 $
 *  $Date: 2003/04/25 01:47:40 $
 */

/*!
 *  \defgroup GPFit GP Fitness
 *  \ingroup GPF
 *  \brief Genetic programming specific fitness measure and related elements, part of the GP
 *  framework.
 */

#ifndef Beagle_GP_FitnessKoza_hpp
#define Beagle_GP_FitnessKoza_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/Stats.hpp"
#include "beagle/Fitness.hpp"

namespace Beagle {
namespace GP {

/*!
 *  \class FitnessKoza beagle/GP/FitnessKoza.hpp "beagle/GP/FitnessKoza.hpp"
 *  \brief Koza's fitness class.
 *  \ingroup GPF
 *  \ingroup GPFit
 *  \par Note:
 *    Fitness measure express by Koza in Genetic Programming I. Only Normalized fitness
 *    is used in the natural selection process, others fitness are only indications.
 */
class FitnessKoza : public Fitness {

public:

  //! GP::FitnessKoza allocator type.
  typedef AllocatorT<FitnessKoza,Fitness::Alloc>
          Alloc;
  //! GP::FitnessKoza handle type.
  typedef PointerT<FitnessKoza,Fitness::Handle>
          Handle;
  //! GP::FitnessKoza bag type.
  typedef ContainerT<FitnessKoza,Fitness::Bag>
          Bag;

           FitnessKoza();
  explicit FitnessKoza(float inNormalizedFitness,
                       float inAdjustedFitness,
                       float inStandardizedFitness,
                       float inRawFitness,
                       unsigned int inHits);
  virtual ~FitnessKoza() { }

  /*!
   *  \brief Return normalized fitness value.
   *  \return Normalized fitness value.
   */
  inline float getNormalizedFitness() const
  {
    return mNormalizedFitness;
  }

  /*!
   *  \brief Return adjusted fitness value.
   *  \return Adjusted fitness value.
   */
  inline float getAdjustedFitness() const
  {
    return mAdjustedFitness;
  }

  /*!
   *  \brief Return standardized fitness value.
   *  \return Standardized fitness value.
   */
  inline float getStandardizedFitness() const
  {
    return mStandardizedFitness;
  }

  /*!
   *  \brief Return raw fitness value.
   *  \return Raw fitness value.
   */
  inline float getRawFitness() const
  {
    return mRawFitness;
  }

  /*!
   *  \brief Return hits measure value.
   *  \return Hits measure value.
   */
  inline unsigned int getHits() const
  {
    return mHits;
  }

  virtual void calculateStats(Beagle::Deme& ioDeme, Beagle::Context& ioContext) const;
  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
          void setFitness(float inNormalizedFitness, float inAdjustedFitness,
                          float inStandardizedFitness, float inRawFitness,
                          unsigned int inHits);
  virtual void write(OutputStream& ioOS) const;

private:
  float        mNormalizedFitness;    //!< Normalized fitness measure.
  float        mAdjustedFitness;      //!< Adjusted fitness measure.
  float        mStandardizedFitness;  //!< Standardized fitness measure.
  float        mRawFitness;           //!< Standardized fitness measure.
  unsigned int mHits;                 //!< Number of hits.

};

}
}

#endif // Beagle_GP_FitnessKoza_hpp

