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
 *  \file    MaxGenerationTermOp.hpp
 *  \brief   Definition of the class MaxGenerationTermOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: MaxGenerationTermOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_MaxGenerationTermOp_hpp
#define Beagle_MaxGenerationTermOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/TerminationCheckOp.hpp"


namespace Beagle {

/*!
 *  \brief Check for termination criterion reached operator class.
 */
class MaxGenerationTermOp : public TerminationCheckOp {

public:

  // Nested standard Beagle Object types
  //! MaxGenerationTermOp allocator type
  typedef AllocatorT<MaxGenerationTermOp,TerminationCheckOp::Alloc>
          Alloc;
  //! MaxGenerationTermOp handle type.
  typedef PointerT<MaxGenerationTermOp,TerminationCheckOp::Handle>
          Handle;
  //! MaxGenerationTermOp mixed bag type.
  typedef BagT<MaxGenerationTermOp,TerminationCheckOp::MixedBag>
          MixedBag;
  //! MaxGenerationTermOp uniform bag type.
  typedef UniformBagT<MaxGenerationTermOp,TerminationCheckOp::UnifBag>
          UnifBag;

  explicit MaxGenerationTermOp(std::string inName=std::string("MaxGenerationTermOp"));
  virtual ~MaxGenerationTermOp() { }   //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual bool terminate(const Deme& inDeme, const Context& inContext);

protected:
  UInt::Handle mMaxGeneration;

};

}

#endif // Beagle_TerminationCheckOp_hpp
