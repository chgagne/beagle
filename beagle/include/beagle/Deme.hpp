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
 *  \file   beagle/Deme.hpp
 *  \brief  Definition of the class Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.15 $
 *  $Date: 2003/03/20 16:40:57 $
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
#include "beagle/ContainerAllocator.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/Genotype.hpp"
#include "beagle/Individual.hpp"
#include "beagle/IndividualAlloc.hpp"
#include "beagle/PopulationStats.hpp"

namespace Beagle {


/*!
 *  \brief An deme is a population of individual, a "hall of fame", and some statistics.
 */
class Deme : public Individual::Bag {

public:

  //! Deme allocator type.
  typedef ContainerAllocatorT<Deme,Individual::Bag::Alloc,Individual::Alloc>
          Alloc;
  //! Deme handle type.
  typedef PointerT<Deme,Individual::Bag::Handle>
          Handle;
  //! Deme mixed bag type.
  typedef ContainerT<Deme,Individual::Bag::Bag>
          Bag;

  explicit Deme(Individual::Alloc::Handle inIndividualAlloc=NULL, unsigned int inN=0);
  explicit Deme(Individual::Alloc::Handle inIndividualAlloc, unsigned int inN,
                GenerationStats::Alloc::Handle inGenStatsAlloc);
           Deme(const Deme& inOriginalDeme);
  virtual ~Deme() { }

  Deme& operator=(const Deme& inOriginalDeme);

  /*!
   *  \brief Get the current deme Hall-of-Fame.
   *  \return Constant reference to the Hall-of-Fame.
   */
  inline const Individual::Bag& getHallOfFame() const
  {
    return *mHallOfFame;
  }

  /*!
   *  \brief Get the deme evolution statistics.
   *  \return Constant reference to the deme evolution statistics.
   */
  inline const PopulationStats& getStats() const
  {
    return *mStats;
  }

  virtual void copyData(const Container& inOrigContainer);
  virtual void read(InputStream& ioIS);
  virtual void readHallOfFame(InputStream& ioIS);
  virtual void readStats(InputStream& ioIS);
  virtual void readPopulation(InputStream& ioIS);
  virtual bool updateHallOfFame(unsigned int inSizeHOF);
  virtual bool updateHOFWithIndividual(unsigned int inSizeHOF, const Individual& inIndividual);
  virtual void updateStats(GenerationStats::Handle inNewGenerationStats);
  virtual void write(OutputStream& ioOS) const;
  virtual void writeHallOfFame(OutputStream& ioOS) const;
  virtual void writeStats(OutputStream& ioOS) const;
  virtual void writePopulation(OutputStream& ioOS) const;

protected:
  Individual::Bag::Handle  mHallOfFame;    //!< Best deme's individuals of the run.
  PopulationStats::Handle  mStats;         //!< Deme evolution statistics.

};

}

#endif // Beagle_Deme_hpp
