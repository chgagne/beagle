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
 *  \file    beagle/ReadMilestoneOp.hpp
 *  \brief   Definition of the class ReadMilestoneOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:48:02 $
 */

#ifndef Beagle_ReadMilestoneOp_hpp
#define Beagle_ReadMilestoneOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/String.hpp"


namespace Beagle {

/*!
 *  \brief Read a milestone operator class.
 */
class ReadMilestoneOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! ReadMilestoneOp allocator type
  typedef AllocatorT<ReadMilestoneOp,Operator::Alloc>
          Alloc;
  //! ReadMilestoneOp handle type.
  typedef PointerT<ReadMilestoneOp,Operator::Handle>
          Handle;
  //! ReadMilestoneOp bag type.
  typedef ContainerT<ReadMilestoneOp,Operator::Bag>
          Bag;

  explicit ReadMilestoneOp(std::string inName=std::string("ReadMilestoneOp"));
  virtual ~ReadMilestoneOp() { }

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);
  virtual void readMilestone(Vivarium& outVivarium, Context& outContext, std::string inFilename);

private:
  String::Handle mMilestoneName;  //!< Name of the milestone to read.

};

}

#endif // Beagle_ReadMilestoneOp_hpp
