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
 *  \file    beagle/GP/src/SwapMutationOp.cpp
 *  \brief   Source code of class GP::SwapMutationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 21:09:18 $
 */

#include <algorithm>
#include <string>

#include "beagle/GP/SwapMutationOp.hpp"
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
GP::SwapMutationOp::SwapMutationOp(std::string inName) :
  Beagle::MutationOp(inName),
  mGeneMutateProba(NULL),
  mDistributionProba(NULL),
  mNumberAttempts(NULL),
  mConstrainedTree(NULL)
{ }


/*!
 *  \brief Initialize the GP swap mutation operator.
 *  \param ioSystem System of the evolution.
 */
void GP::SwapMutationOp::initialize(Beagle::System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered(std::string("gp.swapmut.proba"))) {
    mMutationProba =
      castHandleT<Float>(ioSystem.getRegister().getEntry(std::string("gp.swapmut.proba")));
  } else {
    mMutationProba = new Float(0.05);
    Register::Description lProbaDescription(
      std::string("Individual swap mutation proba."),
      std::string("Float"),
      std::string("0.05"),
      std::string("Single individual swap mutation probability for a generation.")
    );
    ioSystem.getRegister().addEntry(std::string("gp.swapmut.proba"),
                                    mMutationProba, lProbaDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("gp.swapmut.treeproba"))) {
    mGeneMutateProba = castHandleT<Float>(
      ioSystem.getRegister().getEntry(std::string("gp.swapmut.treeproba")));
  } else {
    mGeneMutateProba = new Float(1.0);
    Register::Description lGeneDescription(
      std::string("Tree swap mutation probability"),
      std::string("Float"),
      std::string("1.0"),
      std::string("Mutation probability of a GP tree during an individual swap mutation.")
    );
    ioSystem.getRegister().addEntry(std::string("gp.swapmut.treeproba"),
                                    mGeneMutateProba, lGeneDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("gp.swapmut.distribproba"))) {
    mDistributionProba = castHandleT<Float>(
      ioSystem.getRegister().getEntry(std::string("gp.swapmut.distribproba")));
  } else {
    mDistributionProba = new Float(0.5);
    Register::Description lDistributionDescription(
      std::string("Swap mutation distribution proba."),
      std::string("Float"),
      std::string("0.5"),
      std::string("Probability that a swap mutation point is a branch (node with sub-trees). ")+
      std::string("Value of 1.0 means that all swap mutation points are branches, ")+
      std::string("value of 0.0 means that all swap mutation points are leaves.")
    );
    ioSystem.getRegister().addEntry(std::string("gp.swapmut.distribproba"),
                                    mDistributionProba, lDistributionDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("gp.attempts"))) {
    mNumberAttempts = castHandleT<UInt>(
      ioSystem.getRegister().getEntry(std::string("gp.attempts")));
  } else {
    mNumberAttempts = new UInt(50);
    Register::Description lDescription(
      std::string("Number of modification attempts"),
      std::string("UInt"),
      std::string("50"),
      std::string("Number of attempts to modify a tree in a genetic operation before resigning.")
    );
    ioSystem.getRegister().addEntry(std::string("gp.attempts"),
                                    mNumberAttempts, lDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("gp.constrained"))) {
    mConstrainedTree = castHandleT<Bool>(
      ioSystem.getRegister().getEntry(std::string("gp.constrained")));
  } else {
    mConstrainedTree = new Bool(false);
    Register::Description lDescription(
      std::string("Constrained tree flag"),
      std::string("Bool"),
      std::string("false"),
      std::string("Flag indicates if topologicaly constrained trees are used. ")+
      std::string("Set this flag true when using strongly-typed GP.")
    );
    ioSystem.getRegister().addEntry(std::string("gp.constrained"),
                                    mConstrainedTree, lDescription);
  }
}


/*!
 *  \brief Swap mutate a GP individual.
 *  \param ioIndividual GP individual to swap mutate.
 *  \param ioContext Context of the evolution.
 */
void GP::SwapMutationOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
  GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
  GP::Context& lContext = castObjectT<GP::Context&>(ioContext);
  double lDistrProba = mDistributionProba->getWrappedValue();
  unsigned int lNumberAttempts = mNumberAttempts->getWrappedValue();
  bool lConstrainedTree = mConstrainedTree->getWrappedValue();
  GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
  unsigned int lOldTreeIndex = lContext.getGenotypeIndex();
  for(unsigned int i=0; i<lIndividual.size(); i++) {
    if(lContext.getSystem().getRandomizer().rollUniform(0.,1.) >=
       mGeneMutateProba->getWrappedValue()) continue;
    GP::Tree& lTree = *lIndividual[i];
    Beagle_AssertM(lTree.size() > 0);
    unsigned int lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lTree.size()-1);
    if(lTree.size() > 1) {
      bool lTypeNode = (lContext.getSystem().getRandomizer().rollUniform(0., 1.) < lDistrProba);
      while((lTree[lChoosenNode].mPrimitive->getNumberArguments() != 0) != lTypeNode) {
        lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lTree.size()-1);
      }
    }
    Primitive::Handle lOriginalPrimitive = lTree[lChoosenNode].mPrimitive;
    PrimitiveSet& lPrimitiveSet = *lContext.getSystem().getPrimitiveSuperSet()[i];
    unsigned int lNbArgsPrimit = lTree[lChoosenNode].mPrimitive->getNumberArguments();
    if(lConstrainedTree) lTree.setContextToNode(lChoosenNode, lContext);
    for(unsigned int lAttempt=0; lAttempt<lNumberAttempts; lAttempt++) {
      Primitive::Handle lChoosenPrimitive =
        lPrimitiveSet.selectPrimitiveWithKArguments(lNbArgsPrimit, lContext.getSystem());
      lTree[lChoosenNode].mPrimitive = lChoosenPrimitive->giveReference(lContext);
      if(lConstrainedTree) {
        lContext.setGenotypeHandle(lIndividual[i]);
        lContext.setGenotypeIndex(i);
        if(lTree.validateSubTree(lChoosenNode, lContext)) break;
        else lTree[lChoosenNode].mPrimitive = lOriginalPrimitive;
      }
      else break;
    }
  }
  lContext.setGenotypeHandle(lOldTreeHandle);
  lContext.setGenotypeIndex(lOldTreeIndex);
}

