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
 *  $Revision: 1.25 $
 *  $Date: 2003/04/29 19:26:50 $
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
#include "beagle/Stats.hpp"
#include "beagle/DemeAlloc.hpp"

namespace Beagle {

/*!
 *  \class Deme beagle/Deme.hpp "beagle/Deme.hpp"
 *  \brief An deme is a population of individual, a "hall of fame", and some statistics.
 *  \ingroup ECF
 *  \ingroup Pop
 */
class Deme : public Individual::Bag {

public:

  //! Deme allocator type.
  typedef DemeAlloc
          Alloc;
  //! Deme handle type.
  typedef PointerT<Deme,Individual::Bag::Handle>
          Handle;
  //! Deme mixed bag type.
  typedef ContainerT<Deme,Individual::Bag::Bag>
          Bag;

  explicit Deme(Stats::Alloc::Handle inStatsAlloc,
                Individual::Alloc::Handle inIndividualAlloc=NULL, 
                unsigned int inN=0);   
           Deme(const Deme& inOriginalDeme);
  virtual ~Deme() { }

  Deme& operator=(const Deme& inOriginalDeme);

  virtual void copyData(const Container& inOrigContainer);
  virtual void read(InputStream& ioIS);
  virtual void readHallOfFame(InputStream& ioIS);
  virtual void readStats(InputStream& ioIS);
  virtual void readPopulation(InputStream& ioIS);
  virtual bool updateHallOfFame(unsigned int inSizeHOF, Context& ioContext);
  virtual bool updateHOFWithIndividual(unsigned int inSizeHOF,
                                       const Individual& inIndividual,
                                       Context& ioContext);
  virtual void write(OutputStream& ioOS) const;
  virtual void writeHallOfFame(OutputStream& ioOS) const;
  virtual void writeStats(OutputStream& ioOS) const;
  virtual void writePopulation(OutputStream& ioOS) const;
  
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
   *  \return Constant handle to the deme evolution statistics.
   */
  inline const Stats::Handle getStats() const
  {
    return mStats;
  }

  /*!
   *  \brief Get the deme evolution statistics.
   *  \return Handle to the deme evolution statistics.
   */
  inline Stats::Handle getStats()
  {
    return mStats;
  }

  /*!
   *  \brief Get the statistics allocator.
   *  \return Handle to the evolution statistics allocator.
   */
  inline const Stats::Alloc::Handle getStatsAlloc() const
  {
    return mStatsAlloc;
  }

  /*!
   *  \brief Get the statistics allocator.
   *  \return Handle to the evolution statistics allocator.
   */
  inline Stats::Alloc::Handle getStatsAlloc()
  {
    return mStatsAlloc;
  }

  /*!
   *  \brief Set the statistics allocator.
   *  \param inStatsAlloc Statistics allocator.
   */
  inline void setStatsAlloc(Stats::Alloc::Handle inStatsAlloc)
  {
    mStatsAlloc = inStatsAlloc;
  }
  
protected:
  Individual::Bag::Handle  mHallOfFame;      //!< Best deme's individuals of the run.
  Stats::Alloc::Handle     mStatsAlloc;      //!< Statistics allocator.
  Stats::Handle            mStats;           //!< Deme statistics.

public:
  Deme();     // Prohibited constructor!
  
};

}

#endif // Beagle_Deme_hpp
