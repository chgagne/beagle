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
 *  \file    beagle/GP/InitHalfOp.hpp
 *  \brief   Definition of the class GP::InitHalfOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 16:47:49 $
 */

#ifndef Beagle_GP_InitHalfOp_hpp
#define Beagle_GP_InitHalfOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/InitializationOp.hpp"
#include "beagle/GP/InitFullOp.hpp"
#include "beagle/GP/InitGrowOp.hpp"


namespace Beagle {
namespace GP {

/*!
 *  \brief GP trees "half-and-half" initialization operator class.
 */
class InitHalfOp : public InitializationOp {

public:

  // Standard Beagle Object member types
  //! GP::InitHalfOp allocator type.
  typedef AllocatorT<InitHalfOp,InitializationOp::Alloc>
          Alloc;
  //! GP::InitHalfOp handle type.
  typedef PointerT<InitHalfOp,InitializationOp::Handle>
          Handle;
  //! GP::InitGrowOp bag type.
  typedef ContainerT<InitGrowOp,InitializationOp::Bag>
          Bag;

  explicit InitHalfOp(std::string inName=std::string("GP-InitHalfOp"));
  virtual ~InitHalfOp() { }

  virtual void initialize(Beagle::System& ioSystem);
  virtual void initIndividual(Beagle::Individual& outIndividual, Beagle::Context& ioContext);

protected:
  GP::InitFullOp mInitFullOp;  //!< Grow initialization operator.
  GP::InitGrowOp mInitGrowOp;  //!< Grow initialization operator.

};

}
}

#endif // Beagle_GP_InitHalfOp_hpp
