/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/WriteMilestoneOp.hpp
 *  \brief  Definition of the class WriteMilestoneOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2003/03/19 21:21:53 $
 */

#ifndef Beagle_WriteMilestoneOp_hpp
#define Beagle_WriteMilestoneOp_hpp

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
#include "beagle/Bool.hpp"
#include "beagle/UInt.hpp"
#include "beagle/Vivarium.hpp"
#include "beagle/Context.hpp"

namespace Beagle {

/*!
 *  \brief Write a milestone operator class.
 */
class WriteMilestoneOp : public Operator {

public:

  //! WriteMilestoneOp allocator type
  typedef AllocatorT<WriteMilestoneOp,Operator::Alloc>
          Alloc;
  //! WriteMilestoneOp handle type.
  typedef PointerT<WriteMilestoneOp,Operator::Handle>
          Handle;
  //! WriteMilestoneOp bag type.
  typedef ContainerT<WriteMilestoneOp,Operator::Bag>
          Bag;

  explicit WriteMilestoneOp(std::string inName="WriteMilestoneOp");
  virtual ~WriteMilestoneOp() { }

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);
  virtual void writeMilestone(const Vivarium& inVivarium,
                              const Context& inContext,
                              std::string inFilename);

private:
  String::Handle        mMilestonePrefix;     //!< Prefix of the milestone filenames.
  UInt::Handle          mWritingInterval;     //!< Milestone's writing interval (in generation).
  Bool::Handle          mPerDemeMilestone;    //!< True: write a milestone for every deme.
  Bool::Handle          mOverwriteMilestone;  //!< True: Overwrite file. False: Backup everything.
  IntegerVector::Handle mPopSize;             //!< Population size for the evolution.

};

}

#endif // Beagle_WriteMilestoneOp_hpp
