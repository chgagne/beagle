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
 *  \file    WriteMilestoneOp.cpp
 *  \brief   Source code of class WriteMilestoneOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 11, 2002
 *
 *  $Id: WriteMilestoneOp.cpp,v 1.8 2002/03/20 21:00:01 cgagne Exp cgagne $
 */

#include <fstream>

#include "beagle/WriteMilestoneOp.hpp"
#include "beagle/PipedInputStream.hpp"
#include "beagle/PipedOutputStream.hpp"
#include "beagle/IntegerVector.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a milestone writer operator.
 */
WriteMilestoneOp::WriteMilestoneOp(std::string inName) :
  Operator(inName),
  mMilestonePrefix(new String(std::string(""))),
  mWritingInterval(new UInt(0)),
  mPerDemeMilestone(new Bool(false)),
  mOverrideMilestone(new Bool(true))
{ }


/*!
 *  \brief Initialize the write milestone operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void WriteMilestoneOp::initialize(System& ioSystem)
{
  Register::Description lPrefixDescription(
    std::string("Milestone file prefix"),
    std::string("String"),
    std::string("\"\""),
    std::string("Prefix to the file containing the evolution milestones. ")+
    std::string("When \"\", no milestone is written.")
  );
  ioSystem.getRegister().addEntry(std::string("milestone.prefix"),
                                  mMilestonePrefix,
                                  lPrefixDescription);

  Register::Description lIntervalDescription(
    std::string("Milestone saving interval"),
    std::string("UInt"),
    std::string("0"),
    std::string("Milestone saving interval (in number of generations). ")+
    std::string("When zero, only the last generation milestone is saved.")
  );
  ioSystem.getRegister().addEntry(std::string("milestone.interval"),
                                  mWritingInterval,
                                  lIntervalDescription);

  Register::Description lPerdemeDescription(
    std::string("Per deme saving flag"),
    std::string("Bool"),
    std::string("0"),
    std::string("Flag that indicate if a milestone is written for each deme. ")+
    std::string("If true, an evolution milestone is written for each deme. ")+
    std::string("If false, one milestone is written per generation interval.")
  );
  ioSystem.getRegister().addEntry(std::string("milestone.perdeme"),
                                  mPerDemeMilestone,
                                  lPerdemeDescription);

  Register::Description lOverrideDescription(
    std::string("Over-writting flag"),
    std::string("Bool"),
    std::string("1"),
    std::string("Flag indicate if the old milestones are over-written. ")+
    std::string("If true, milestones are over-written, if false they are not.")
  );
  ioSystem.getRegister().addEntry(std::string("milestone.overwrite"),
                                  mOverrideMilestone,
                                  lOverrideDescription);
}


/*!
 *  \brief Apply the characteristic operation.
 *  \param ioDeme Deme to use to write the milestone.
 *  \param ioContext Context of the evolution.
 */
void WriteMilestoneOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(mMilestonePrefix->getWrappedValue().empty()) return;
  if(mMilestonePrefix->getWrappedValue() == std::string("")) return;
  if(mWritingInterval->getWrappedValue() == 0) return;
  if((ioContext.getGeneration() % mWritingInterval->getWrappedValue()) != 0) return;
  IntegerVector::Handle lPopSize =
    object_cast<IntegerVector>(ioContext.getSystem().getRegister()["pop.size"]);
  if((mPerDemeMilestone->getWrappedValue() == false) &&
     (ioContext.getDemeIndex() != (lPopSize->size()-1))) return;
  std::string lFilename = mMilestonePrefix->getWrappedValue();
  if(mPerDemeMilestone->getWrappedValue()) {
    lFilename += std::string(".d") + uint2str(ioContext.getDemeIndex());
  }
  if(mOverrideMilestone->getWrappedValue() == false) {
    lFilename += std::string(".g") + uint2str(ioContext.getGeneration());
  }
  lFilename += std::string(".ms");
  writeMilestone(ioContext.getVivarium(), ioContext, lFilename);
}


/*!
 *  \brief Read an evolution milestone.
 *  \param outVivarium Vivarium of the evolution.
 *  \param outContext  Context of the evolution,
 *  \param inFilename  Filename of the milestone.
 *  \throw IOException If a read error occured.
 */
void WriteMilestoneOp::readMilestone(Vivarium& outVivarium, Context& outContext,
                                     std::string inFilename)
{
  std::ifstream lIFStream(inFilename.c_str());
  PipedInputStream lPipedIFStream(lIFStream);
  try {
    lPipedIFStream.extractStartTag(std::string("Milestone"));
  } catch(IOException& inException) {
    throw ValidationException(
      std::string("The evolution milestone file given is an invalid! ") +
      std::string("(Filename: \"") + inFilename + std::string("\")")
    );
  }
  std::string lGenString;
  bool lGenPresent = lPipedIFStream.extractAttribute(std::string("generation"),lGenString);
  if(lGenPresent == false)
    throw Beagle_IOExceptionM(lPipedIFStream, "Generation attribute not present in milestone");
  outContext.setGeneration(str2uint(lGenString));
  std::string lDemeString;
  bool lDemePresent = lPipedIFStream.extractAttribute(std::string("deme"),lDemeString);
  if(lDemePresent == false)
    throw Beagle_IOExceptionM(lPipedIFStream, "Deme index attribute not present in milestone");
  outContext.setDemeIndex(str2uint(lDemeString));
  outContext.getSystem().getRegister().read(lPipedIFStream);
  outVivarium.read(lPipedIFStream);
  lPipedIFStream.extractEndTag();
  lPipedIFStream.close();
  lIFStream.close();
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
  std::ofstream lOFStream(inFilename.c_str());
  PipedOutputStream lPipedOFStream(lOFStream);
  lPipedOFStream.insertStartTag(std::string("Milestone"));
  lPipedOFStream.insertAttribute(std::string("generation"),
                                 uint2str(inContext.getGeneration()));
  lPipedOFStream.insertAttribute(std::string("deme"),
                                 uint2str(inContext.getDemeIndex()));
  inContext.getSystem().getRegister().write(lPipedOFStream);
  inVivarium.write(lPipedOFStream);
  lPipedOFStream.insertEndTag();
  lPipedOFStream.close();
  lOFStream.close();
}



