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
 *  \file    beagle/src/WriteMilestoneOp.cpp
 *  \brief   Source code of class WriteMilestoneOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2002/06/12 21:09:24 $
 */

#include <fstream>

#include "beagle/WriteMilestoneOp.hpp"
#include "beagle/PipedOutputStream.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a milestone writer operator.
 */
WriteMilestoneOp::WriteMilestoneOp(std::string inName) :
  Operator(inName),
  mMilestonePrefix(NULL),
  mWritingInterval(NULL),
  mPerDemeMilestone(NULL),
  mOverwriteMilestone(NULL),
  mPopSize(NULL)
{ }


/*!
 *  \brief Initialize the write milestone operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void WriteMilestoneOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered(std::string("milestone.prefix"))) {
    mMilestonePrefix =
      castHandleT<String>(ioSystem.getRegister().getEntry(std::string("milestone.prefix")));
  } else {
    mMilestonePrefix = new String(std::string(""));
    Register::Description lPrefixDescription(
      std::string("Milestone file prefix"),
      std::string("String"),
      std::string("\"\""),
      std::string("Prefix to the file containing the evolution milestones. ")+
      std::string("When \"\", no milestone is written.")
    );
    ioSystem.getRegister().addEntry(std::string("milestone.prefix"),
                                    mMilestonePrefix, lPrefixDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("milestone.interval"))) {
    mWritingInterval =
      castHandleT<UInt>(ioSystem.getRegister().getEntry(std::string("milestone.interval")));
  } else {
    mWritingInterval = new UInt(0);
    Register::Description lIntervalDescription(
      std::string("Milestone saving interval"),
      std::string("UInt"),
      std::string("0"),
      std::string("Milestone saving interval (in number of generations). ")+
      std::string("When zero, only the last generation milestone is saved.")
    );
    ioSystem.getRegister().addEntry(std::string("milestone.interval"),
                                    mWritingInterval, lIntervalDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("milestone.perdeme"))) {
    mPerDemeMilestone =
      castHandleT<Bool>(ioSystem.getRegister().getEntry(std::string("milestone.perdeme")));
  } else {
    mPerDemeMilestone = new Bool(false);
    Register::Description lPerdemeDescription(
      std::string("Per deme saving flag"),
      std::string("Bool"),
      std::string("0"),
      std::string("Flag that indicate if a milestone is written for each deme. ")+
      std::string("If true, an evolution milestone is written for each deme. ")+
      std::string("If false, one milestone is written per generation interval.")
    );
    ioSystem.getRegister().addEntry(std::string("milestone.perdeme"),
                                    mPerDemeMilestone, lPerdemeDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("milestone.overwrite"))) {
    mOverwriteMilestone =
      castHandleT<Bool>(ioSystem.getRegister().getEntry(std::string("milestone.overwrite")));
  } else {
    mOverwriteMilestone = new Bool(true);
    Register::Description lOverwriteDescription(
      std::string("Over-writing flag"),
      std::string("Bool"),
      std::string("1"),
      std::string("Flag indicate if the old milestones are over-written. ")+
      std::string("If true, milestones are over-written, if false they are not.")
    );
    ioSystem.getRegister().addEntry(std::string("milestone.overwrite"),
                                    mOverwriteMilestone, lOverwriteDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("pop.size"))) {
    mPopSize = castHandleT<IntegerVector>(ioSystem.getRegister().getEntry(std::string("pop.size")));
  } else {
    mPopSize = new IntegerVector(1,100);
    Register::Description lDescription(
      std::string("Size of the population"),
      std::string("IntegerVector"),
      std::string("100"),
      std::string("Size of the population (number of individuals in each deme). ")+
      std::string("Format is S1/S2/.../Sn, where Si is the size of the ith deme.")
    );
    ioSystem.getRegister().addEntry(std::string("pop.size"), mPopSize, lDescription);
  }
}


/*!
 *  \brief Apply the characteristic operation.
 *  \param ioDeme Deme to use to write the milestone.
 *  \param ioContext Context of the evolution.
 */
void WriteMilestoneOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(mMilestonePrefix->getWrappedValue().empty()) return;
  if(ioContext.getContinueFlag() == true) {
    if(mWritingInterval->getWrappedValue() == 0) return;
    if((ioContext.getGeneration() % mWritingInterval->getWrappedValue()) != 0) return;
    if((mPerDemeMilestone->getWrappedValue() == false) &&
       (ioContext.getDemeIndex() != (mPopSize->size()-1))) return;
  }
  std::string lFilename = mMilestonePrefix->getWrappedValue();
  if(mPerDemeMilestone->getWrappedValue()) {
    lFilename += std::string(".d") + uint2str(ioContext.getDemeIndex());
  }
  if(mOverwriteMilestone->getWrappedValue() == false) {
    lFilename += std::string(".g") + uint2str(ioContext.getGeneration());
  }
  lFilename += std::string(".ms");
  writeMilestone(ioContext.getVivarium(), ioContext, lFilename);
}


/*!
 *  \brief Write an evolution milestone.
 *  \param inVivarium Vivarium of the evolution.
 *  \param inContext  Context of the evolution,
 *  \param inFilename Filename of the milestone.
 */
void WriteMilestoneOp::writeMilestone(const Vivarium& inVivarium, const Context& inContext,
                                      std::string inFilename)
{
  unsigned int lGeneration = inContext.getGeneration();
  unsigned int lDemeIndex  = inContext.getDemeIndex();
  std::ofstream lOFStream(inFilename.c_str());
  PipedOutputStream lPipedOFStream(lOFStream);
  lPipedOFStream.insertStartTag(std::string("Milestone"));
  lPipedOFStream.insertAttribute(std::string("generation"), uint2str(lGeneration));
  lPipedOFStream.insertAttribute(std::string("deme"), uint2str(lDemeIndex));
  inContext.getSystem().getRegister().write(lPipedOFStream);
  inVivarium.write(lPipedOFStream);
  lPipedOFStream.insertEndTag();
  lPipedOFStream.close();
  lOFStream.close();
}



