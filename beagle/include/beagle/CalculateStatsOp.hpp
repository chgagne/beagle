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
 *  \file    beagle/CalculateStatsOp.hpp
 *  \brief   Definition of the class CalculateStatsOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 16:47:56 $
 */

#ifndef Beagle_CalculateStatsOp_hpp
#define Beagle_CalculateStatsOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/ContainerAllocator.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Calculate statistics of a deme, for a generation, operator class.
 */
class CalculateStatsOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! CalculateStatsOp allocator type
  typedef AllocatorT<CalculateStatsOp,Operator::Alloc>
          Alloc;
  //! CalculateStatsOp handle type.
  typedef PointerT<CalculateStatsOp,Operator::Handle>
          Handle;
  //! CalculateStatsOp mixed bag type.
  typedef ContainerT<CalculateStatsOp,Operator::Bag>
          Bag;

  explicit CalculateStatsOp(std::string inName=std::string("CalculateStatsOp"));
  virtual ~CalculateStatsOp() { }

  virtual void operate(Deme& ioDeme, Context& ioContext);

};

}

#endif // Beagle_CalculateStatsOp_hpp
