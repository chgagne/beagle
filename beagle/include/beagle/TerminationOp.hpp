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
 *  \file    beagle/TerminationOp.hpp
 *  \brief   Definition of the class TerminationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 16:48:03 $
 */

#ifndef Beagle_TerminationOp_hpp
#define Beagle_TerminationOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/IntegerVector.hpp"


namespace Beagle {

/*!
 *  \brief Check for termination criterion reached operator class.
 */
class TerminationOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! TerminationOp allocator type
  typedef AllocatorT<TerminationOp,Operator::Alloc>
          Alloc;
  //! TerminationOp handle type.
  typedef PointerT<TerminationOp,Operator::Handle>
          Handle;
  //! TerminationOp bag type.
  typedef ContainerT<TerminationOp,Operator::Bag>
          Bag;

  explicit TerminationOp(std::string inName=std::string("TerminationOp"));
  virtual ~TerminationOp() { }

  /*!
   *  \brief Check if the termination criterion is reached.
   *  \param inDeme Actual deme of the evolution.
   *  \param inContext Actual evolution context.
   *  \return True if the ending criterion is reached, false if not.
   */
  virtual bool terminate(const Deme& inDeme, const Context& inContext) = 0;

  virtual void operate(Deme& ioDeme, Context& ioContext);

};

}

#endif // Beagle_TerminationOp_hpp
