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
 *  \file    TerminationCheckOp.hpp
 *  \brief   Definition of the class TerminationCheckOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: TerminationCheckOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_TerminationCheckOp_hpp
#define Beagle_TerminationCheckOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Check for termination criterion reached operator class.
 */
class TerminationCheckOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! TerminationCheckOp allocator type
  typedef AllocatorT<TerminationCheckOp,Operator::Alloc>
          Alloc;
  //! TerminationCheckOp handle type.
  typedef PointerT<TerminationCheckOp,Operator::Handle>
          Handle;
  //! TerminationCheckOp mixed bag type.
  typedef BagT<TerminationCheckOp,Operator::MixedBag>
          MixedBag;
  //! TerminationCheckOp uniform bag type.
  typedef UniformBagT<TerminationCheckOp,Operator::UnifBag>
          UnifBag;

  explicit TerminationCheckOp(std::string inName=std::string("TerminationCheckOp"));
  virtual ~TerminationCheckOp() { }   //!< \brief Destructor.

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

#endif // Beagle_TerminationCheckOp_hpp
