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
 *  \file    beagle/GP/SwapMutationOp.hpp
 *  \brief   Definition of the class GP::SwapMutationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2002/06/12 16:47:51 $
 */

#ifndef Beagle_GP_SwapMutationOp_hpp
#define Beagle_GP_SwapMutationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/MutationOp.hpp"
#include "beagle/UInt.hpp"
#include "beagle/Float.hpp"
#include "beagle/Bool.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/System.hpp"
#include "beagle/GP/Individual.hpp"

namespace Beagle {
namespace GP {

/*!
 *  \brief GP swap mutation operator class.
 */
class SwapMutationOp : public Beagle::MutationOp {

public:

  // Standard Beagle Object member types.
  //! GP::SwapMutationOp allocator type.
  typedef AllocatorT<SwapMutationOp,Beagle::MutationOp::Alloc>
          Alloc;
  //! GP::SwapMutationOp handle type.
  typedef PointerT<SwapMutationOp,Beagle::MutationOp::Handle>
          Handle;
  //! GP::SwapMutationOp bag type.
  typedef ContainerT<SwapMutationOp,Beagle::MutationOp::Bag>
          Bag;

  explicit SwapMutationOp(std::string inName=std::string("GP-SwapMutationOp"));
  virtual ~SwapMutationOp() { }

  virtual void initialize(Beagle::System& ioSystem);
  virtual void mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);

protected:
  Float::Handle mGeneMutateProba;    //!< Genotype swap mutation probability.
  Float::Handle mDistributionProba;  //!< Swap mutation distribution probability.
  UInt::Handle  mNumberAttempts;     //!< Number of attempts to swap mutate an individual.
  Bool::Handle  mConstrainedTree;    //!< Flag that indicate if the trees are constrained.

};

}
}

#endif // Beagle_GP_SwapMutationOp_hpp
