/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/Vivarium.hpp
 *  \brief   Definition of the class Vivarium.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 16:48:04 $
 */

#ifndef Beagle_Vivarium_hpp
#define Beagle_Vivarium_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/ContainerAllocatorT.hpp"
#include "beagle/Deme.hpp"

namespace Beagle {


/*!
 *  \brief A vivarium is a set of demes.
 */
class Vivarium : public Deme::Bag {

public:

  // Nested standard Beagle Object types
  //! Vivarium allocator type.
  typedef ContainerAllocatorT<Vivarium,Deme::Bag::Alloc,Deme::Alloc>
          Alloc;
  //! Vivarium handle type.
  typedef PointerT<Vivarium,Deme::Bag::Handle>
          Handle;
  //! Vivarium bag type.
  typedef ContainerT<Vivarium,Deme::Bag::Bag>
          Bag;

  explicit Vivarium(Deme::Alloc::Handle inDemeAlloc, unsigned int inN=0);
  explicit Vivarium(Deme::Alloc::Handle inDemeAlloc, unsigned int inN, const Deme& inModel);
  virtual ~Vivarium() { }

  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

};

}

#endif // Beagle_Vivarium_hpp

