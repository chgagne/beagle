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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/GA/src/MutationOp.cpp
 *  \brief  Source code of class GA::MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.34 $
 *  $Date: 2003/09/22 20:56:05 $
 */

#include <algorithm>
#include <string>

#include "beagle/GA/MutationOp.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/GA/Individual.hpp"
#include "beagle/RunTimeException.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA mutation operator.
 *  \param inMutationPbName Mutation probability parameter name used in register.
 *  \param inBitMutatePbName Mutation bit probability parameter name used in register.
 *  \param inName Name of the operator.
 */
GA::MutationOp::MutationOp(std::string inMutationPbName,
                           std::string inBitMutatePbName,
                           std::string inName) :
  Beagle::MutationOp(inMutationPbName, inName),
  mBitMutatePbName(inBitMutatePbName)
{ }


/*!
 *  \brief Initialize the GA mutation operator.
 *  \param ioSystem System of the evolution.
 */
void GA::MutationOp::initialize(System& ioSystem)
{
  Beagle::MutationOp::initialize(ioSystem);
  if(ioSystem.getRegister().isRegistered(mMutationPbName)) {
    ioSystem.getRegister().deleteEntry(mMutationPbName);
  }
  
  if(ioSystem.getRegister().isRegistered(mMutationPbName)) {
    mMutationProba = castHandleT<Float>(ioSystem.getRegister()[mMutationPbName]);
  } else {
    mMutationProba = new Float(float(1.0));
    Register::Description lProbaDescription(
      "Individual mutation probability",
      "Float",
      "1.0",
      "Mutation probability for each GA individual."
    );
    ioSystem.getRegister().addEntry(mMutationPbName, mMutationProba, lProbaDescription);
  }

  if(ioSystem.getRegister().isRegistered(mBitMutatePbName)) {
    mBitMutateProba = castHandleT<Float>(ioSystem.getRegister()[mBitMutatePbName]);
  } else {
    mBitMutateProba = new Float(float(0.01));
    Register::Description lBitDescription(
      "Bit mutation probability",
      "Float",
      "0.01",
      "Mutation probability for each bit."
    );
    ioSystem.getRegister().addEntry(mBitMutatePbName, mBitMutateProba, lBitDescription);
  }
}


/*!
 *  \brief Mutate a GA individual.
 *  \param ioIndividual GA individual to mutate.
 *  \param ioContext Context of the evolution.
 *  \return True if the individual is effectively mutated, false if not.
 */
bool GA::MutationOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
  GA::Individual& lIndividual = castObjectT<GA::Individual&>(ioIndividual);
  Beagle_ValidateParameterM(mBitMutateProba->getWrappedValue()>=0.0,"ga.mut.bitpb","<0");
  bool lMutated = false;
  Beagle_LogVerboseM(
    ioContext.getSystem().getLogger(),
    "mutation", "Beagle::GA::MutationOp",
    std::string("Bit mutation probability is: ")+
    dbl2str(mBitMutateProba->getWrappedValue())
  );
  
  for(unsigned int i=0; i<lIndividual.size(); i++) {
    GA::BitString::Handle lBS = lIndividual[i];
    Beagle_LogVerboseM(
      ioContext.getSystem().getLogger(),
      "mutation", "Beagle::GA::MutationOp",
      std::string("GA Mutating the ")+uint2ordinal(i+1)+" bitstring"
    );
    Beagle_LogDebugM(
      ioContext.getSystem().getLogger(),
      "mutation", "Beagle::GA::MutationOp",
      std::string("The bitstring before GA mutation: ")+lBS->serialize()
    );   
    for(unsigned int j=0; j<lBS->size(); j++) {
      double lRolledPb = ioContext.getSystem().getRandomizer().rollUniform();
      if(lRolledPb <= mBitMutateProba->getWrappedValue()) {
        (*lBS)[j] = !(*lBS)[j];
        lMutated = true;
      }
    }
    if(lMutated) {
      Beagle_LogVerboseM(
        ioContext.getSystem().getLogger(),
        "mutation", "Beagle::GA::MutationOp",
        std::string("The bitstring has been mutated")
      );
      Beagle_LogDebugM(
        ioContext.getSystem().getLogger(),
        "mutation", "Beagle::GA::MutationOp",
        std::string("The bitstring after GA mutation: ")+lBS->serialize()
      );
    }
    else {
      Beagle_LogVerboseM(
        ioContext.getSystem().getLogger(),
        "mutation", "Beagle::GA::MutationOp",
        std::string("The bitstring has not been mutated")
      );
    }
  }
  return lMutated;
}


/*!
 *  \brief Read a mutation operator from XML tree.
 *  \param inNode XML node to use to read crossover operator.
 *  \param inOpMap Operator map to use to read crossover operator.
 */
void GA::MutationOp::readWithMap(XMLNode::Handle& inNode, OperatorMap& inOpMap)
{
  if((inNode->getType() != XMLNode::eTag) || (inNode->getTagName() != getName())) {
    std::ostringstream lOSS;
    lOSS << "tag <" << getName() << "> expected!" << std::flush;
    throw Beagle_IOExceptionNodeM(*inNode, lOSS.str());
  }
  std::string mMutationPbReadName = inNode->getTagAttribute("mutationpb");
  if(mMutationPbReadName.empty() == false) mMutationPbName = mMutationPbReadName;
  std::string mBitMutatePbReadName = inNode->getTagAttribute("mutbitpb");
  if(mBitMutatePbReadName.empty() == false) mBitMutatePbName = mBitMutatePbReadName;
}


/*!
 *  \brief Write mutation operator into XML streamer.
 *  \param ioStreamer XML streamer to write mutation operator into.
 */
void GA::MutationOp::writeContent(XMLStreamer& ioStreamer) const
{
  Beagle::MutationOp::writeContent(ioStreamer);
  ioStreamer.insertAttribute("mutbitpb", mBitMutatePbName);
}


  
