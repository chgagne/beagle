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
 *  \file    beagle/GP/CrossoverOp.hpp
 *  \brief   Definition of the class GP::CrossoverOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 16:47:47 $
 */

#ifndef Beagle_GP_CrossoverOp_hpp
#define Beagle_GP_CrossoverOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/CrossoverOp.hpp"
#include "beagle/Float.hpp"
#include "beagle/UInt.hpp"
#include "beagle/Bool.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Individual.hpp"

namespace Beagle {
namespace GP {

/*!
 *  \brief GP crossover operator class.
 */
class CrossoverOp : public Beagle::CrossoverOp {

public:

  // Standard Beagle Object member types
  //! GP::CrossoverOp allocator type.
  typedef AllocatorT<CrossoverOp,Beagle::CrossoverOp::Alloc>
          Alloc;
  //! GP::CrossoverOp handle type.
  typedef PointerT<CrossoverOp,Beagle::CrossoverOp::Handle>
          Handle;
  //! GP::CrossoverOp bag type.
  typedef ContainerT<CrossoverOp,Beagle::CrossoverOp::Bag>
          Bag;

  explicit CrossoverOp(std::string inName=std::string("GP-CrossoverOp"));
  virtual ~CrossoverOp() { }

  virtual void initialize(Beagle::System& ioSystem);
  virtual void mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
                    Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2);

protected:
  void mateTrees(GP::Tree& ioTree1, unsigned int inNode1, GP::Context& ioContext1,
                 GP::Tree& ioTree2, unsigned int inNode2, GP::Context& ioContext2);

  Float::Handle mDistributionProba;  //!< Distribution probability of crossover.
  UInt::Handle  mMaxTreeDepth;       //!< Maximum allowed depth of trees.
  UInt::Handle  mNumberAttempts;     //!< Number of attempts to mate two individuals.
  Bool::Handle  mConstrainedTree;    //!< Flag that indicate if the trees are constrained.

};

}
}

#endif // Beagle_GP_CrossoverOp_hpp
