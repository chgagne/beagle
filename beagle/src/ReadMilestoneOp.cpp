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
 *  \file    beagle/src/ReadMilestoneOp.cpp
 *  \brief   Source code of class ReadMilestoneOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 21:09:22 $
 */

#include <fstream>

#include "beagle/ReadMilestoneOp.hpp"
#include "beagle/WriteMilestoneOp.hpp"
#include "beagle/PipedInputStream.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a reprise checking operator.
 *  \param inName Name of the operator.
 */
ReadMilestoneOp::ReadMilestoneOp(std::string inName) :
  Operator(inName),
  mMilestoneName(NULL)
{ }


/*!
 *  \brief Initialize the reprise checking operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void ReadMilestoneOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered(std::string("milestone.restart"))) {
    mMilestoneName =
      castHandleT<String>(ioSystem.getRegister().getEntry(std::string("milestone.restart")));
  } else {
    mMilestoneName = new String("");
    Register::Description lDescription(
      std::string("Restart milestone filename"),
      std::string("String"),
      std::string("\"\""),
      std::string("Name of the milestone file from which the evolution is restarted. ")+
      std::string("When \"\", no evolution is restarted.")
    );
    ioSystem.getRegister().addEntry(std::string("milestone.restart"), mMilestoneName, lDescription);
  }
}


/*!
 *  \brief Apply the read milestone operation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void ReadMilestoneOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(mMilestoneName->getWrappedValue().empty()) return;
  readMilestone(ioContext.getVivarium(), ioContext, mMilestoneName->getWrappedValue());
  if(ioContext.getDemeIndex() == (ioContext.getVivarium().size()-1)) {
    ioContext.setGeneration(ioContext.getGeneration()+1);
    ioContext.setDemeIndex(0);
  }
  else ioContext.setDemeIndex(ioContext.getDemeIndex()+1);
}


/*!
 *  \brief Read an evolution milestone.
 *  \param outVivarium Vivarium of the evolution.
 *  \param outContext  Context of the evolution,
 *  \param inFilename  Filename of the milestone.
 *  \throw IOException If a read error occured.
 */
void ReadMilestoneOp::readMilestone(Vivarium& outVivarium,
                                   Context& outContext,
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

