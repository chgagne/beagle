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
 *  \file   beagle/src/WriteMilestoneOp.cpp
 *  \brief  Source code of class WriteMilestoneOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2002/07/18 02:52:31 $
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
  if(ioSystem.getRegister().isRegistered("milestone.prefix")) {
    mMilestonePrefix =
      castHandleT<String>(ioSystem.getRegister().getEntry("milestone.prefix"));
  } else {
    mMilestonePrefix = new String("");
    std::string lLongDescrip = "Prefix to the file containing the evolution milestones. ";
    lLongDescrip += "When \"\", no milestone is written.";
    Register::Description lPrefixDescription(
      "Milestone file prefix",
      "String",
      "\"\"",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("milestone.prefix", mMilestonePrefix, lPrefixDescription);
  }

  if(ioSystem.getRegister().isRegistered("milestone.interval")) {
    mWritingInterval =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("milestone.interval"));
  } else {
    mWritingInterval = new UInt(0);
    std::string lLongDescrip = "Milestone saving interval (in number of generations). ";
    lLongDescrip += "When zero, only the last generation milestone is saved.";
    Register::Description lIntervalDescription(
      "Milestone saving interval",
      "UInt",
      "0",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("milestone.interval", mWritingInterval, lIntervalDescription);
  }

  if(ioSystem.getRegister().isRegistered("milestone.perdeme")) {
    mPerDemeMilestone =
      castHandleT<Bool>(ioSystem.getRegister().getEntry("milestone.perdeme"));
  } else {
    mPerDemeMilestone = new Bool(false);
    std::string lLongDescrip = "Flag that indicate if a milestone is written for each deme. ";
    lLongDescrip += "If true, an evolution milestone is written for each deme. ";
    lLongDescrip += "If false, one milestone is written per generation interval.";
    Register::Description lPerdemeDescription(
      "Per deme saving flag",
      "Bool",
      "0",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("milestone.perdeme", mPerDemeMilestone, lPerdemeDescription);
  }

  if(ioSystem.getRegister().isRegistered("milestone.overwrite")) {
    mOverwriteMilestone =
      castHandleT<Bool>(ioSystem.getRegister().getEntry("milestone.overwrite"));
  } else {
    mOverwriteMilestone = new Bool(true);
    std::string lLongDescrip = "Flag indicate if the old milestones are over-written. ";
    lLongDescrip += "If true, milestones are over-written, if false they are not.";
    Register::Description lOverwriteDescription(
      "Over-writing flag",
      "Bool",
      "1",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("milestone.overwrite",
                                    mOverwriteMilestone, lOverwriteDescription);
  }

  if(ioSystem.getRegister().isRegistered("pop.size")) {
    mPopSize = castHandleT<IntegerVector>(ioSystem.getRegister().getEntry("pop.size"));
  } else {
    mPopSize = new IntegerVector(1,100);
    std::string lLongDescrip = "Size of the population (number of individuals in each deme). ";
    lLongDescrip += "Format is S1/S2/.../Sn, where Si is the size of the ith deme.";
    Register::Description lDescription(
      "Size of the population",
      "IntegerVector",
      "100",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("pop.size", mPopSize, lDescription);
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
    lFilename += ".d";
    lFilename += uint2str(ioContext.getDemeIndex());
  }
  if(mOverwriteMilestone->getWrappedValue() == false) {
    lFilename += ".g";
    lFilename += uint2str(ioContext.getGeneration());
  }
  lFilename += ".ms";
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
  lPipedOFStream.insertStartTag("Milestone");
  lPipedOFStream.insertAttribute("generation", uint2str(lGeneration));
  lPipedOFStream.insertAttribute("deme", uint2str(lDemeIndex));
  inContext.getSystem().getRegister().write(lPipedOFStream);
  inVivarium.write(lPipedOFStream);
  lPipedOFStream.insertEndTag();
  lPipedOFStream.close();
  lOFStream.close();
}



