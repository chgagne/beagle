/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2004 by Christian Gagne and Marc Parizeau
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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/src/TermMaxFitnessOp.cpp
 *  \brief  Source code of class TermMaxFitnessOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2004/01/15 21:08:57 $
 */

#include "beagle/TermMaxFitnessOp.hpp"
#include "beagle/FitnessSimple.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a termination check operator based on a maximum fitness value.
 *  \param inMaxFitness Default maximum fitness value.
 *  \param inName Name of the operator.
 */
TermMaxFitnessOp::TermMaxFitnessOp(float inMaxFitness, std::string inName) :
  TerminationOp(inName),
  mMaxFitnessDefault(inMaxFitness)
{ }


/*!
 *  \brief Initialize the maximum fitness value termination operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void TermMaxFitnessOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ec.term.maxfitness")) {
    mMaxFitness =
      castHandleT<Float>(ioSystem.getRegister().getEntry("ec.term.maxfitness"));
  } else {
    mMaxFitness = new Float(mMaxFitnessDefault);
    Register::Description lDescription(
      "Max fitness term criterion",
      "Float",
      dbl2str(mMaxFitnessDefault),
      "Fitness value to reach before stopping evolution."
    );
    ioSystem.getRegister().addEntry("ec.term.maxfitness", mMaxFitness, lDescription);
  }
}


/*!
 *  \brief Read a max fitness termination operator from an input stream.
 *  \param inNode XML node from which the operator is read.
 *  \param inOpMap Operator map to use to read operator.
 *  \throw IOException If a reading error occurs.
 */
void TermMaxFitnessOp::readWithMap(XMLNode::Handle& inNode, OperatorMap& inOpMap)
{
  if((inNode->getType() != XMLNode::eTag) || (inNode->getTagName() != getName())) {
    std::ostringstream lOSS;
    lOSS << "tag <" << getName() << "> expected!" << std::flush;
    throw Beagle_IOExceptionNodeM(*inNode, lOSS.str());
  }
  std::string lFitnessStr = inNode->getTagAttribute("fitness");
  if(lFitnessStr.empty() == false) {
    mMaxFitnessDefault = str2dbl(lFitnessStr);
    if(mMaxFitness != NULL) mMaxFitness->getWrappedValue() = mMaxFitnessDefault;
  }
}


/*!
 *  \brief Check if the maximum fitness value is reached.
 *  \param inDeme Actual deme of the evolution.
 *  \param ioContext Actual evolution context.
 *  \return True if the ending criterion is reached, false if not.
 */
bool TermMaxFitnessOp::terminate(const Deme& inDeme, Context& ioContext)
{ 
  for(unsigned int i=0; i<inDeme.size(); ++i) {
    FitnessSimple::Handle lFitness =
      castHandleT<FitnessSimple>(inDeme[i]->getFitness());
    if(lFitness->getValue() >= mMaxFitness->getWrappedValue()) {
      Beagle_LogInfoM(
        ioContext.getSystem().getLogger(),
        "termination", "Beagle::TermMaxFitnessOp",
        std::string("Maximum fitness value (") +
        dbl2str(mMaxFitness->getWrappedValue()) +
        std::string(") termination criterion reached by the ") +
        uint2ordinal(i+1) + std::string(" individual (") +
        dbl2str(lFitness->getValue()) + std::string(")")
      );
      return true;
    }
  }

  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "termination", "Beagle::TermMaxFitnessOp",
    std::string("Maximum fitness value (") +
    dbl2str(mMaxFitness->getWrappedValue()) +
    std::string(") termination criterion not reached ")  
  );
  return false;
}


/*!
 *  \brief Write a max fitness termination operator into an output stream.
 *  \param ioStreamer Output stream in which the operator is written.
 */
void TermMaxFitnessOp::write(XMLStreamer& ioStreamer) const
{
  ioStreamer.openTag(getName());
  if(mMaxFitness != NULL)
    ioStreamer.insertAttribute("fitness", dbl2str(mMaxFitness->getWrappedValue()));
  else ioStreamer.insertAttribute("fitness", dbl2str(mMaxFitnessDefault));
  ioStreamer.closeTag(false);
}
