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
 *  \file    SimpleFitness.hpp
 *  \brief   Definition of the class SimpleFitness.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 15, 2002
 *
 *  $Id: SimpleFitness.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_SimpleFitness_hpp
#define Beagle_SimpleFitness_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/Stats.hpp"
#include "beagle/Fitness.hpp"

namespace Beagle {

/*!
 *  \brief Simple fitness class, made of a unique measure.
 */
class SimpleFitness : public Fitness {

public:

  // Nested standard Beagle Object types
  //! SimpleFitness allocator type.
  typedef AllocatorT<SimpleFitness,Fitness::Alloc>
          Alloc;
  //! SimpleFitness handle type.
  typedef PointerT<SimpleFitness,Fitness::Handle>
          Handle;
  //! SimpleFitness mixed bag type.
  typedef BagT<SimpleFitness,Fitness::MixedBag>
          MixedBag;
  //! SimpleFitness uniform bag type.
  typedef UniformBagT<SimpleFitness,Fitness::UnifBag>
          UnifBag;

           SimpleFitness();
  explicit SimpleFitness(float inFitness);
  virtual ~SimpleFitness() { }  //!< \brief Destructor.

  /*!
   *  \brief Return fitness value.
   *  \return Fitness value.
   */
  inline float getValue() const
  {
    return mFitness;
  }

  /*!
   *  \brief Set the fitness value and validity.
   *  \param inFitness New fitness value.
   */
  inline void setValue(float inFitness)
  {
    mFitness = inFitness;
    setValid();
  }

  virtual GenerationStats::Handle calculateStats(const Deme& inDeme,
                                                 const Context& inContext) const;
  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

private:
  float mFitness;  //!< Unique measure of the fitness.

};

}

#endif // Beagle_SimpleFitness_hpp

