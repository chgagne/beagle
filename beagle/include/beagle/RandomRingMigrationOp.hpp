/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/RandomRingMigrationOp.hpp
 *  \brief  Definition of the class RandomRingMigrationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/10/28 02:03:57 $
 */

#ifndef Beagle_RandomRingMigrationOp_hpp
#define Beagle_RandomRingMigrationOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/MigrationOp.hpp"
#include "beagle/Individual.hpp"
#include "beagle/IndividualAlloc.hpp"

namespace Beagle {

/*!
 *  \brief Migrate individuals choosen randomly, following a ring topology, operator class.
 */
class RandomRingMigrationOp : public MigrationOp {

public:

  //! RandomRingMigrationOp allocator type
  typedef AllocatorT<RandomRingMigrationOp,MigrationOp::Alloc>
          Alloc;
  //! RandomRingMigrationOp handle type.
  typedef PointerT<RandomRingMigrationOp,MigrationOp::Handle>
          Handle;
  //! RandomRingMigrationOp bag type.
  typedef ContainerT<RandomRingMigrationOp,MigrationOp::Bag>
          Bag;

  explicit RandomRingMigrationOp(std::string inName="RandomRingMigrationOp");
  virtual ~RandomRingMigrationOp() { }

  virtual void migrate(Deme& ioDeme, Context& ioContext, unsigned int inNumberMigrants);

protected:
  Individual::Bag mMigrationBuffer;   //!< Individual buffer for the ring migration.

};

}

#endif // Beagle_RandomRingMigrationOp_hpp
