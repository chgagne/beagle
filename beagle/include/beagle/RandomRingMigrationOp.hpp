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
 *  \file    RandomRingMigrationOp.hpp
 *  \brief   Definition of the class RandomRingMigrationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 25, 2002
 *
 *  $Id: RandomRingMigrationOp.hpp,v 1.3 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_RandomRingMigrationOp_hpp
#define Beagle_RandomRingMigrationOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/MigrationOp.hpp"
#include "beagle/Individual.hpp"

namespace Beagle {

/*!
 *  \brief Migrate individuals choosen randomly, following a ring topology, operator class.
 */
class RandomRingMigrationOp : public MigrationOp {

public:

  // Nested standard Beagle Object types
  //! RandomRingMigrationOp allocator type
  typedef AllocatorT<RandomRingMigrationOp,MigrationOp::Alloc>
          Alloc;
  //! RandomRingMigrationOp handle type.
  typedef PointerT<RandomRingMigrationOp,MigrationOp::Handle>
          Handle;
  //! RandomRingMigrationOp mixed bag type.
  typedef BagT<RandomRingMigrationOp,MigrationOp::MixedBag>
          MixedBag;
  //! RandomRingMigrationOp uniform bag type.
  typedef UniformBagT<RandomRingMigrationOp,MigrationOp::UnifBag>
          UnifBag;

  explicit RandomRingMigrationOp(std::string inName=std::string("RandomRingMigrationOp"));
  virtual ~RandomRingMigrationOp() { }   //!< \brief Destructor.

  virtual void migrate(Deme& ioDeme, Context& ioContext, unsigned int inNumberMigrants);

protected:
  Individual::MixedBag mMigrationBuffer; //!< Individual buffer for the ring migration.

};

}

#endif // Beagle_RandomRingMigrationOp_hpp
