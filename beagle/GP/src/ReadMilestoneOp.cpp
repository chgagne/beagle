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
 *  \file   beagle/GP/src/ReadMilestoneOp.cpp
 *  \brief  Source code of class GP::ReadMilestoneOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2002/07/17 21:05:39 $
 */

#include <fstream>

#include "beagle/GP/ReadMilestoneOp.hpp"
#include "beagle/GP/Vivarium.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/PipedInputStream.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP read milestone operator.
 *  \param inName Name of the operator.
 */
GP::ReadMilestoneOp::ReadMilestoneOp(std::string inName) :
  Beagle::ReadMilestoneOp(inName)
{ }


/*!
 *  \brief Read an GP evolution milestone.
 *  \param outVivarium Vivarium of the evolution.
 *  \param outContext  Context of the evolution,
 *  \param inFilename  Filename of the milestone.
 *  \throw IOException If a read error occured.
 */
void GP::ReadMilestoneOp::readMilestone(Beagle::Vivarium& outVivarium,
                                        Beagle::Context& outContext,
                                        std::string inFilename)
{
  GP::Vivarium& lVivarium = castObjectT<GP::Vivarium&>(outVivarium);
  GP::Context& lContext = castObjectT<GP::Context&>(outContext);

  std::ifstream lIFStream(inFilename.c_str());
  PipedInputStream lPipedIFStream(lIFStream);
  try {
    lPipedIFStream.extractStartTag("Milestone");
  } catch(IOException& inException) {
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
  lContext.getSystem().getRegister().read(lPipedIFStream);
  lVivarium.readWithContext(lPipedIFStream, lContext);
  lPipedIFStream.extractEndTag();
  lPipedIFStream.close();
  lIFStream.close();
}

