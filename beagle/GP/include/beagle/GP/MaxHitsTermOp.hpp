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
 *  \file   beagle/GP/MaxHitsTermOp.hpp
 *  \brief  Definition of the type MaxHitsTermOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/10/30 05:18:58 $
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
#include "beagle/UInt.hpp"


namespace Beagle {
namespace GP {

/*!
 *  \brief Maximum number of hits termination operator.
 */
class MaxHitsTermOp : public TerminationOp {

public:

  //! MaxHitsTermOp allocator type.
  typedef AllocatorT<MaxHitsTermOp,TerminationOp::Alloc>
          Alloc;
  //!< MaxHitsTermOp handle type.
  typedef PointerT<MaxHitsTermOp,TerminationOp::Handle>
          Handle;
  //!< MaxHitsTermOp bag type.
  typedef ContainerT<MaxHitsTermOp,TerminationOp::Bag>
          Bag;

  explicit MaxHitsTermOp(unsigned int inMaxHits=1,
                         TerminationOp::Handle inNextTermOp=NULL,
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
