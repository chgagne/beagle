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
 *  \file    beagle/GP/MaxHitsTermOp.hpp
 *  \brief   Definition of the type MaxHitsTermOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 16:47:49 $
 */

#ifndef Beagle_GP_MaxHitsTermOp_hpp
#define Beagle_GP_MaxHitsTermOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/TerminationOp.hpp"
#include "beagle/MaxGenerationTermOp.hpp"
#include "beagle/UInt.hpp"


namespace Beagle {
namespace GP {

/*!
 *  Stop the evolution at after a given number of generations, or when the number of hits
 *  reach the maximum value.
 *  \brief Maximum number of hits and generation termination operator.
 */
class MaxHitsTermOp : public MaxGenerationTermOp {

public:

  // Nested standard Beagle Object types
  //! MaxHitsTermOp allocator type.
  typedef AllocatorT<MaxHitsTermOp,MaxGenerationTermOp::Alloc>
          Alloc;
  //!< MaxHitsTermOp handle type.
  typedef PointerT<MaxHitsTermOp,MaxGenerationTermOp::Handle>
          Handle;
  //!< MaxHitsTermOp bag type.
  typedef ContainerT<MaxHitsTermOp,MaxGenerationTermOp::Bag>
          Bag;

  explicit MaxHitsTermOp(unsigned int inMaxHits=1,
                         std::string  inName="MaxHitsTermOp");
  virtual ~MaxHitsTermOp() { }

  virtual void initialize(Beagle::System& ioSystem);
  virtual bool terminate(const Beagle::Deme& inDeme, const Beagle::Context& inContext);

protected:
  UInt::Handle mMaxHits;          //!< Number of hits needed to stop an evolution.
  unsigned int mMaxHitsDefault;   //!< Default value of max. hits parameter.

};

}
}


#endif // Beagle_GP_MaxHitsTermOp_hpp
