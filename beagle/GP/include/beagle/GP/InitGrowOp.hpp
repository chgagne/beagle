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
 *  \file    beagle/GP/InitGrowOp.hpp
 *  \brief   Definition of the class GP::InitGrowOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 16:47:49 $
 */

#ifndef Beagle_GP_InitGrowOp_hpp
#define Beagle_GP_InitGrowOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/InitializationOp.hpp"
#include "beagle/UInt.hpp"
#include "beagle/Bool.hpp"
#include "beagle/GP/Tree.hpp"


namespace Beagle {
namespace GP {

/*!
 *  \brief GP trees "grow" initialization operator class.
 */
class InitGrowOp : public InitializationOp {

public:

  // Standard Beagle Object member types
  //! GP::InitGrowOp allocator type.
  typedef AllocatorT<InitGrowOp,InitializationOp::Alloc>
          Alloc;
  //! GP::InitGrowOp handle type.
  typedef PointerT<InitGrowOp,InitializationOp::Handle>
          Handle;
  //! GP::InitGrowOp bag type.
  typedef ContainerT<InitGrowOp,InitializationOp::Bag>
          Bag;

  explicit InitGrowOp(std::string inName=std::string("GP-InitGrowOp"));
  virtual ~InitGrowOp() { }

          void initConstrainedTreeGrow(GP::Tree& outTree,
                                       unsigned int inMinDepth,
                                       unsigned int inMaxDepth,
                                       GP::Context& ioContext) const;
  virtual void initialize(Beagle::System& ioSystem);
  virtual void initIndividual(Beagle::Individual& outIndividual, Beagle::Context& ioContext);
          void initTreeGrow(GP::Tree& outTree,
                            unsigned int inMinDepth,
                            unsigned int inMaxDepth,
                            GP::Context& ioContext) const;

protected:
  unsigned int initConstrainedSubTreeGrow(GP::Tree& ioTree,
                                          unsigned int inMinDepth,
                                          unsigned int inMaxDepth,
                                          GP::Context& ioContext) const;
  unsigned int initSubTreeGrow(GP::Tree& ioTree,
                               unsigned int inMinDepth,
                               unsigned int inMaxDepth,
                               GP::Context& ioContext) const;

  UInt::Handle mMaxTreeDepth;     //!< Maximum depth of the initialized trees.
  UInt::Handle mMinTreeDepth;     //!< Minimum depth of the initialized trees.
  UInt::Handle mNumberAttempts;   //!< Number of attempts in each initialization.
  Bool::Handle mConstrainedTree;  //!< Flag that indicate whether the trees are constrained or not.

};

}
}

#endif // Beagle_GP_InitGrowOp_hpp
