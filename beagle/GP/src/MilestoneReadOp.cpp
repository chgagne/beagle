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
 *  \file   beagle/GP/src/MilestoneReadOp.cpp
 *  \brief  Source code of class GP::MilestoneReadOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.17 $
 *  $Date: 2003/04/25 01:47:41 $
 */

#include <fstream>

#include "beagle/GP/MilestoneReadOp.hpp"
#include "beagle/GP/Vivarium.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/PipedInputStream.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP read milestone operator.
 *  \param inName Name of the operator.
 */
GP::MilestoneReadOp::MilestoneReadOp(std::string inName) :
  Beagle::MilestoneReadOp(inName)
{ }


/*!
 *  \brief Read an GP evolution milestone.
 *  \param outVivarium Vivarium of the evolution.
 *  \param ioContext   Context of the evolution,
 *  \param inFilename  Filename of the milestone.
 *  \throw IOException If a read error occured.
 */
void GP::MilestoneReadOp::readMilestone(Beagle::Vivarium& outVivarium,
                                        Beagle::Context& ioContext,
                                        std::string inFilename)
{
  GP::Vivarium& lVivarium = castObjectT<GP::Vivarium&>(outVivarium);
  GP::Context& lContext = castObjectT<GP::Context&>(ioContext);

  std::ifstream lIFStream(inFilename.c_str());
  PipedInputStream lPipedIFStream(lIFStream);
  try {
    lPipedIFStream.extractStartTag("Milestone");
  } catch(IOException&) {
    std::string lMessage = "The evolution milestone file given is an invalid! ";
    lMessage += "(Filename: \"";
    lMessage += inFilename;
    lMessage += "\")";
    throw ValidationException(lMessage);
  }
  std::string lGenString;
  bool lGenPresent = lPipedIFStream.extractAttribute("generation",lGenString);
  if(lGenPresent == false)
    throw Beagle_IOExceptionM(lPipedIFStream, "Generation attribute not present in milestone");
  lContext.setGeneration(str2uint(lGenString));
  std::string lDemeString;
  bool lDemePresent = lPipedIFStream.extractAttribute("deme",lDemeString);
  if(lDemePresent == false)
    throw Beagle_IOExceptionM(lPipedIFStream, "Deme index attribute not present in milestone");
  lContext.setDemeIndex(str2uint(lDemeString));
  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "milestone", "Beagle::GP::MilestoneReadOp",
    "Reading register part of milestone"
  );
  lContext.getSystem().getRegister().read(lPipedIFStream);
  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "milestone", "Beagle::GP::MilestoneReadOp",
    "Reading population part of milestone"
  );
  lVivarium.readWithContext(lPipedIFStream, lContext);
  lPipedIFStream.extractEndTag();
  lPipedIFStream.close();
  lIFStream.close();
}

