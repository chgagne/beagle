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
 *  \file    Deme.hpp
 *  \brief   Definition of the class Deme.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    January 30, 2002
 *
 *  $Id: Deme.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Deme_hpp
#define Beagle_Deme_hpp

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
#include "beagle/UnifBagAlloc.hpp"
#include "beagle/UnifBagAllocT.hpp"
#include "beagle/Genotype.hpp"
#include "beagle/Individual.hpp"
#include "beagle/IndividualAlloc.hpp"
#include "beagle/Stats.hpp"

namespace Beagle {


/*!
 *  \brief An deme is a population of individual + a "hall of fame" and some statistics.
 */
class Deme : public Individual::UnifBag {

public:

  // Nested standard Beagle Object types
  //! Deme allocator type.
  typedef UnifBagAllocT<Deme,Individual::UnifBag::Alloc,Individual::Alloc>
          Alloc;
  //! Deme handle type.
  typedef PointerT<Deme,Individual::UnifBag::Handle>
          Handle;
  //! Deme mixed bag type.
  typedef BagT<Deme,Individual::UnifBag::MixedBag>
          MixedBag;
  //! Deme uniform bag type.
  typedef UniformBagT<Deme,Individual::UnifBag::UnifBag>
          UnifBag;

  explicit Deme(Individual::Alloc::Handle inIndividualAlloc, unsigned int inN=0);
  explicit Deme(Individual::Alloc::Handle inIndividualAlloc,
                unsigned int inN, const Individual& inModel);
  virtual ~Deme() { }  //!< \brief Destructor.

  /*!
   *  \brief Get the current deme Hall-of-Fame.
   *  \return Constant reference to the Hall-of-Fame.
   */
  inline const Individual::UnifBag& getHallOfFame() const
  {
    return mHallOfFame;
  }

  /*!
   *  \brief Get the deme evolution statistics.
   *  \return Constant reference to the deme evolution statistics.
   */
  inline const PopulationStats& getStats() const
  {
    return mStats;
  }

  virtual void read(InputStream& ioIS);
  virtual bool updateHallOfFame(unsigned int inSizeHOF);
  virtual void updateStats(GenerationStats::Handle inNewGenerationStats);
  virtual void write(OutputStream& ioOS) const;

protected:
  Individual::UnifBag  mHallOfFame;        //!< Best deme's individuals of the run.
  PopulationStats      mStats;             //!< Deme evolution statistics.

};

}

#endif // Beagle_Deme_hpp
