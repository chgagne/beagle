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
 *  \file   beagle/src/TermMaxGenOp.cpp
 *  \brief  Source code of class TermMaxGenOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.29 $
 *  $Date: 2003/04/28 20:22:12 $
 */

#include "beagle/TermMaxGenOp.hpp"
#include "beagle/IntegerVector.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a termination check operator based on a maximum generation value.
 *  \param inNextTermOp Handle to the next termination check operator.
 *  \param inName Name of the operator.
 */
TermMaxGenOp::TermMaxGenOp(TerminationOp::Handle inNextTermOp,
                           std::string inName) :
  TerminationOp(inNextTermOp,inName),
  mMaxGeneration(NULL),
  mPopSize(NULL)
{ }


/*!
 *  \brief Initialize the maximum generation termination operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void TermMaxGenOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ec.term.maxgen")) {
    mMaxGeneration =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.term.maxgen"));
  } else {
    mMaxGeneration = new UInt(50);
    std::string lLongDescrip = "Maximum number of generations for the evolution. ";
    lLongDescrip += "A zero value means that there is no generation limit.";
    Register::Description lDescription(
      "Max generation term criterion",
      "UInt",
      "50",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ec.term.maxgen", mMaxGeneration, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("ec.pop.size")) {
    mPopSize = castHandleT<IntegerVector>(ioSystem.getRegister().getEntry("ec.pop.size"));
  } else {
    mPopSize = new IntegerVector(1,100);
    std::string lLongDescrip("Number of demes and size of each deme of the population. ");
    lLongDescrip += "The format of an IntegerVector is S1/S2/.../Sn, where Si is the ith value. ";
    lLongDescrip += "The size of the IntegerVector is the number of demes present in the ";
    lLongDescrip += "vivarium, while each value of the vector is the size of the corresponding ";
    lLongDescrip += "deme.";
    Register::Description lDescription(
      "Vivarium and demes sizes",
      "IntegerVector",
      "100",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ec.pop.size", mPopSize, lDescription);
  }
}


/*!
 *  \brief Check if the maximum number of generation is reached.
 *  \param inDeme Actual deme of the evolution.
 *  \param ioContext Actual evolution context.
 *  \return True if the ending criterion is reached, false if not.
 */
bool TermMaxGenOp::terminate(const Deme& inDeme, Context& ioContext)
{
  if(mMaxGeneration->getWrappedValue() == 0) return false;
  if(ioContext.getGeneration() > mMaxGeneration->getWrappedValue()) {
    Beagle_LogInfoM(
      ioContext.getSystem().getLogger(),
      "termination", "Beagle::TermMaxGenOp",
      std::string("Maximum number of allowed generations overpassed (")+
      uint2str(mMaxGeneration->getWrappedValue())+std::string(")")
    );
    Beagle_LogDetailedM(
      ioContext.getSystem().getLogger(),
      "termination", "Beagle::TermMaxGenOp",
      std::string("Actual generation number is: ")+uint2str(ioContext.getGeneration())
    );   
    return true;
  }
  if((ioContext.getGeneration() == mMaxGeneration->getWrappedValue()) &&
     (ioContext.getDemeIndex() == (ioContext.getVivarium().size()-1))) {
    Beagle_LogInfoM(
      ioContext.getSystem().getLogger(),
      "termination", "Beagle::TermMaxGenOp",
      std::string("Maximum number of allowed generations reached (")+
      uint2str(mMaxGeneration->getWrappedValue())+std::string(")")
    );    
    return true;
  }
  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "termination", "Beagle::TermMaxGenOp",
    std::string("Continuing as the maximimum number of generations not reached (")+
    uint2str(mMaxGeneration->getWrappedValue())+std::string(")")
  );   
  return false;
}


