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
 *  \file    CalculateStatsOp.hpp
 *  \brief   Definition of the class CalculateStatsOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: CalculateStatsOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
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
#include "beagle/Bag.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/UnifBagAllocT.hpp"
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
  typedef BagT<CalculateStatsOp,Operator::MixedBag>
          MixedBag;
  //! CalculateStatsOp uniform bag type.
  typedef UniformBagT<CalculateStatsOp,Operator::UnifBag>
          UnifBag;

  explicit CalculateStatsOp(std::string inName=std::string("CalculateStatsOp"));
  virtual ~CalculateStatsOp() { }   //!< \brief Destructor.

  virtual void operate(Deme& ioDeme, Context& ioContext);

};

}

#endif // Beagle_CalculateStatsOp_hpp
