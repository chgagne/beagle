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
 *  \file    beagle/GP/PrimitiveSuperSet.hpp
 *  \brief   Definition of the type GP::PrimitiveSuperSet.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:47:50 $
 */


#ifndef Beagle_GP_PrimitiveSuperSet_hpp
#define Beagle_GP_PrimitiveSuperSet_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/GP/PrimitiveSet.hpp"

namespace Beagle {
namespace GP {


// Forward declaration
class System;


/*!
 *  \brief The GP primitive super set class.
 */
class PrimitiveSuperSet : public PrimitiveSet::Bag {

public:

  // Nested standard Beagle Object types
  //! GP::PrimitiveSuperSet allocator type.
  typedef AllocatorT<PrimitiveSuperSet,PrimitiveSet::Bag::Alloc>
          Alloc;
  //! GP::PrimitiveSuperSet handle type.
  typedef PointerT<PrimitiveSuperSet,PrimitiveSet::Bag::Handle>
          Handle;
  //! GP::PrimitiveSuperSet bag type.
  typedef ContainerT<PrimitiveSuperSet,PrimitiveSet::Bag::Bag>
          Bag;

           PrimitiveSuperSet() { }
  virtual ~PrimitiveSuperSet() { }

  virtual void initialize(GP::System& ioSystem);
  virtual void insert(PrimitiveSet::Handle inPrimitiveSet);
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

};

}
}

#endif // Beagle_GP_PrimitiveSuperSet_hpp
