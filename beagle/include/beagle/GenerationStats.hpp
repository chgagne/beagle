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
 *  \file   beagle/GenerationStats.hpp
 *  \brief  Definition of class GenerationStats.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2003/03/19 21:21:51 $
 */

#ifndef Beagle_GenerationStats_hpp
#define Beagle_GenerationStats_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/ContainerAllocatorT.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/MeasureStats.hpp"


namespace Beagle {

/*!
 *  \brief Generation statistics measure.
 */
class GenerationStats : public MeasureStats::Bag {

public:

  //! GenerationStats allocator type.
  typedef ContainerAllocatorT<GenerationStats,MeasureStats::Bag::Alloc,MeasureStats::Alloc>
          Alloc;
  //! GenerationStats handle type.
  typedef PointerT<GenerationStats,MeasureStats::Bag::Handle>
          Handle;
  //! GenerationStats bag type.
  typedef ContainerT<GenerationStats,MeasureStats::Bag::Bag>
          Bag;

  explicit GenerationStats(MeasureStats::Alloc::Handle inTypeAlloc=NULL,
                           unsigned int inN=0);
  explicit GenerationStats(MeasureStats::Alloc::Handle inTypeAlloc,
                           unsigned int inN, const MeasureStats& inModel);
  virtual ~GenerationStats() { }

  virtual void copyData(const Container& inOrigContainer);
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

};

}

#endif // Beagle_GenerationStats_hpp
