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
 *  \file   beagle/GP/src/MutationSwapOp.cpp
 *  \brief  Source code of class GP::MutationSwapOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.33 $
 *  $Date: 2003/05/28 14:15:37 $
 */

#include <algorithm>
#include <string>

#include "beagle/GP/MutationSwapOp.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveSet.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/System.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP swap mutation operator.
 *  \param inName Name of the operator.
 */
GP::MutationSwapOp::MutationSwapOp(std::string inName) :
  Beagle::MutationOp(inName),
  mDistributionProba(NULL),
  mNumberAttempts(NULL),
  mConstrainedTree(NULL)
{ }


/*!
 *  \brief Initialize the GP swap mutation operator.
 *  \param ioSystem System of the evolution.
 */
void GP::MutationSwapOp::initialize(Beagle::System& ioSystem)
{
  Beagle::MutationOp::initialize(ioSystem);
  if(ioSystem.getRegister().isRegistered("ec.mut.prob")) {
    ioSystem.getRegister().deleteEntry("ec.mut.prob");
  }

  if(ioSystem.getRegister().isRegistered("gp.mutswap.indpb")) {
    mMutationProba =
      castHandleT<Float>(ioSystem.getRegister().getEntry("gp.mutswap.indpb"));
  } else {
    mMutationProba = new Float(float(0.05));
    std::string lLongDescrip = "Swap mutation probability for an individual. ";
    lLongDescrip += "Swap mutation consists in exchanging the primitive associated to a ";
    lLongDescrip += "node by one having the same number of arguments.";
    Register::Description lProbaDescription(
      "Individual swap mutation proba.",
      "Float",
      "0.05",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("gp.mutswap.indpb", mMutationProba, lProbaDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.mutswap.distrpb")) {
    mDistributionProba = castHandleT<Float>(
      ioSystem.getRegister().getEntry("gp.mutswap.distrpb"));
  } else {
    mDistributionProba = new Float(float(0.5));
    std::string lLongDescrip =
      "Probability that a swap mutation point is a branch (node with sub-trees). ";
    lLongDescrip += "Value of 1.0 means that all swap mutation points are branches, ";
    lLongDescrip += "and value of 0.0 means that all swap mutation points are leaves. ";
    lLongDescrip += "Swap mutation consists in exchanging the primitive associated to a ";
    lLongDescrip += "node by one having the same number of arguments.";
    Register::Description lDistributionDescription(
      "Swap mutation distribution proba.",
      "Float",
      "0.5",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("gp.mutswap.distrpb",
                                    mDistributionProba, lDistributionDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.try")) {
    mNumberAttempts = castHandleT<UInt>(ioSystem.getRegister().getEntry("gp.try"));
  } else {
    mNumberAttempts = new UInt(2);
    std::string lLongDescrip = "Maximum number of attempts to modify a GP tree in a genetic ";
    lLongDescrip += "operation. As there is topological constraints on GP trees (i.e. tree ";
    lLongDescrip += "depth limit), it is often necessary to try a genetic operation several times.";
    Register::Description lDescription(
      "Max number of attempts",
      "UInt",
      "2",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("gp.try", mNumberAttempts, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.stronglytyped")) {
    mConstrainedTree = castHandleT<Bool>(ioSystem.getRegister().getEntry("gp.stronglytyped"));
  } else {
    mConstrainedTree = new Bool(false);
    std::string lLongDescrip = "Flag indicates whether topologically constrained trees are used. ";
    lLongDescrip += "Set this flag to true when using strongly-typed GP.";
    Register::Description lDescription(
      "Constrained tree flag",
      "Bool",
      "false",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("gp.stronglytyped", mConstrainedTree, lDescription);
  }
}


/*!
 *  \brief Swap mutate a GP individual.
 *  \param ioIndividual GP individual to swap mutate.
 *  \param ioContext Context of the evolution.
 *  \return True if the individual is effectively mutated, false if not.
 */
bool GP::MutationSwapOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
  GP::Individual& lIndividual  = castObjectT<GP::Individual&>(ioIndividual);
  GP::Context& lContext        = castObjectT<GP::Context&>(ioContext);
  double lDistrProba           = mDistributionProba->getWrappedValue();
  unsigned int lNumberAttempts = mNumberAttempts->getWrappedValue();
  bool lConstrainedTree        = mConstrainedTree->getWrappedValue();
  bool lMutationDone           = false;
  
  unsigned int lNbNodes = 0;
  for(unsigned int i=0; i<lIndividual.size(); i++) lNbNodes += lIndividual[i]->size();
  if(lNbNodes == 0) return false;
  unsigned int lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lNbNodes-1);
  unsigned int lChoosenTree = 0;
  for(; (lChoosenTree+1)<lIndividual.size(); lChoosenTree++) {
    if(lChoosenNode < lIndividual[lChoosenTree]->size()) break;
    else lChoosenNode -= lIndividual[lChoosenTree]->size();
  }
  GP::Tree& lTree = *lIndividual[lChoosenTree];
  if(lTree.size() == 0) return false;
     
  GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
  unsigned int lOldTreeIndex = lContext.getGenotypeIndex();

  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "mutation", "Beagle::GP::MutationSwapOp",
    std::string("Individual before GP swap mutation: ")+ioIndividual.serialize()
  );
  
  if(lTree.size() > 1) {
    bool lTypeNode = (lContext.getSystem().getRandomizer().rollUniform(0., 1.) < lDistrProba);
    while((lTree[lChoosenNode].mPrimitive->getNumberArguments() != 0) != lTypeNode) {
      lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lTree.size()-1);
    }
  }
  Primitive::Handle lOriginalPrimitive = lTree[lChoosenNode].mPrimitive;

  Beagle_LogVerboseM(
    ioContext.getSystem().getLogger(),
    "mutation", "Beagle::GP::MutationSwapOp",
    std::string("Trying to GP swap mutate the ")+uint2ordinal(lChoosenNode+1)+
    std::string(" node (primitive: \"")+lOriginalPrimitive->getName()+
    std::string("\" nb args: ")+uint2str(lOriginalPrimitive->getNumberArguments())+
    std::string(") of the ")+uint2ordinal(lChoosenTree+1)+std::string(" tree")
  ); 
  
  PrimitiveSet& lPrimitiveSet = *lContext.getSystem().getPrimitiveSuperSet()[lChoosenTree];
  unsigned int lNbArgsPrimit = lTree[lChoosenNode].mPrimitive->getNumberArguments();
  if(lConstrainedTree) lTree.setContextToNode(lChoosenNode, lContext);
  for(unsigned int lAttempt=0; lAttempt < lNumberAttempts; lAttempt++) {
    Primitive::Handle lChoosenPrimitive =
      lPrimitiveSet.selectPrimitiveWithKArguments(lNbArgsPrimit, lContext.getSystem());
    lTree[lChoosenNode].mPrimitive = lChoosenPrimitive->giveReference(lContext);

    Beagle_LogVerboseM(
      ioContext.getSystem().getLogger(),
      "mutation", "Beagle::GP::MutationSwapOp",
      std::string("Trying the primitive \"")+lChoosenPrimitive->getName()+
      std::string("\"")
    );

    if(lConstrainedTree) {
      lContext.setGenotypeHandle(lIndividual[lChoosenTree]);
      lContext.setGenotypeIndex(lChoosenTree);
      if(lTree.validateSubTree(lChoosenNode, lContext)) {
        lMutationDone = true;
        Beagle_LogVerboseM(
          ioContext.getSystem().getLogger(),
          "mutation", "Beagle::GP::MutationSwapOp",
          "Swap mutation valid"
        );
        break;
      }
      else {
        lTree[lChoosenNode].mPrimitive = lOriginalPrimitive;
        Beagle_LogVerboseM(
          ioContext.getSystem().getLogger(),
          "mutation", "Beagle::GP::MutationSwapOp",
          "Swap mutation invalid"
        );
      }
    }
    else {
      lMutationDone = true;
      Beagle_LogVerboseM(
        ioContext.getSystem().getLogger(),
        "mutation", "Beagle::GP::MutationSwapOp",
        "Swap mutation valid"
      );
      break;
    }
  }
  
  lContext.setGenotypeHandle(lOldTreeHandle);
  lContext.setGenotypeIndex(lOldTreeIndex);

  if(lMutationDone) {
    Beagle_LogDebugM(
      ioContext.getSystem().getLogger(),
      "mutation", "Beagle::GP::MutationSwapOp",
      std::string("Individual after GP swap mutation: ")+
      ioIndividual.serialize()
    ); 
  }
  else {
    Beagle_LogVerboseM(
      ioContext.getSystem().getLogger(),
      "mutation", "Beagle::GP::MutationSwapOp",
      "Unable to GP swap mutate the individual"
    );
  }
  
  return lMutationDone;
}

