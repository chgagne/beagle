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
 *  \file    beagle/GA/MutationOp.hpp
 *  \brief   Definition of the class GA::MutationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 16:47:43 $
 */

#ifndef Beagle_GA_MutationOp_hpp
#define Beagle_GA_MutationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/MutationOp.hpp"


namespace Beagle {
namespace GA {

/*!
 *  \brief GA mutation operator class.
 */
class MutationOp : public Beagle::MutationOp {

public:

  // Standard Beagle Object member types.
  //! GA::MutationOp allocator type.
  typedef AllocatorT<MutationOp,Beagle::MutationOp::Alloc>
          Alloc;
  //! GA::MutationOp handle type.
  typedef PointerT<MutationOp,Beagle::MutationOp::Handle>
          Handle;
  //! GA::MutationOp bag type.
  typedef ContainerT<MutationOp,Beagle::MutationOp::Bag>
          Bag;

  explicit MutationOp(std::string inName=std::string("GA-MutationOp"));
  virtual ~MutationOp() { }

  virtual void initialize(System& ioSystem);
  virtual void mutate(Beagle::Individual& ioIndividual, Context& ioContext);

protected:
  Float::Handle mGeneMutateProba;  //!< Genotype mutation probability.
  Float::Handle mBitMutateProba;   //!< Single bit mutation probability.

};

}
}

#endif // Beagle_GA_MutationOp_hpp
