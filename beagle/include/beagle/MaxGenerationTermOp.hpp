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
 *  \file   beagle/MaxGenerationTermOp.hpp
 *  \brief  Definition of the class MaxGenerationTermOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2002/10/30 05:18:58 $
 */

#ifndef Beagle_MaxGenerationTermOp_hpp
#define Beagle_MaxGenerationTermOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/TerminationOp.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/UInt.hpp"
#include "beagle/Context.hpp"
#include "beagle/System.hpp"


namespace Beagle {

/*!
 *  \brief Check for termination criterion reached operator class.
 */
class MaxGenerationTermOp : public TerminationOp {

public:

  //! MaxGenerationTermOp allocator type
  typedef AllocatorT<MaxGenerationTermOp,TerminationOp::Alloc>
          Alloc;
  //! MaxGenerationTermOp handle type.
  typedef PointerT<MaxGenerationTermOp,TerminationOp::Handle>
          Handle;
  //! MaxGenerationTermOp bag type.
  typedef ContainerT<MaxGenerationTermOp,TerminationOp::Bag>
          Bag;

  explicit MaxGenerationTermOp(TerminationOp::Handle inNextTermOp=NULL,
                               std::string inName="MaxGenerationTermOp");
  virtual ~MaxGenerationTermOp() { }

  virtual void initialize(System& ioSystem);
  virtual bool terminate(const Deme& inDeme, const Context& inContext);

protected:
  UInt::Handle mMaxGeneration;     //!< Maximum number of generation of the evolution.
  IntegerVector::Handle mPopSize;  //!< Population size for the evolution.

};

}

#endif // Beagle_TerminationCheckOp_hpp
