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
 *  \file    WriteMilestoneOp.hpp
 *  \brief   Definition of the class WriteMilestoneOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 11, 2002
 *
 *  $Id: WriteMilestoneOp.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_WriteMilestoneOp_hpp
#define Beagle_WriteMilestoneOp_hpp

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
 *  \brief Write a milestone operator class.
 */
class WriteMilestoneOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! WriteMilestoneOp allocator type
  typedef AllocatorT<WriteMilestoneOp,Operator::Alloc>
          Alloc;
  //! WriteMilestoneOp handle type.
  typedef PointerT<WriteMilestoneOp,Operator::Handle>
          Handle;
  //! WriteMilestoneOp mixed bag type.
  typedef BagT<WriteMilestoneOp,Operator::MixedBag>
          MixedBag;
  //! WriteMilestoneOp uniform bag type.
  typedef UniformBagT<WriteMilestoneOp,Operator::UnifBag>
          UnifBag;

  explicit WriteMilestoneOp(std::string inName=std::string("WriteMilestoneOp"));
  virtual ~WriteMilestoneOp() { }  //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);
  static  void readMilestone(Vivarium& outVivarium,Context& outContext,std::string inFilename);
  static  void writeMilestone(const Vivarium& inVivarium,const Context& inContext,
                              std::string inFilename);

private:
  String::Handle mMilestonePrefix;     //!< Prefix of the milestone filenames.
  UInt::Handle   mWritingInterval;     //!< Milestone's writing interval (in generation).
  Bool::Handle   mPerDemeMilestone;    //!< True: write a milestone for every deme.
  Bool::Handle   mOverrideMilestone;   //!< True: Override file. False: Backup everything.

};

}

#endif // Beagle_WriteMilestoneOp_hpp
