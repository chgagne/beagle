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
 *  \file   beagle/GP/src/StandardMutationOp.cpp
 *  \brief  Source code of class GP::StandardMutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.9 $
 *  $Date: 2002/07/17 21:05:39 $
 */

#include <algorithm>
#include <string>

#include "beagle/GP/StandardMutationOp.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveSet.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/System.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP standard mutation operator.
 *  \param inName Name of the operator.
 */
GP::StandardMutationOp::StandardMutationOp(std::string inName) :
  Beagle::MutationOp(inName),
  mGeneMutateProba(NULL),
  mMaxRegenerationDepth(NULL),
  mMaxTreeDepth(NULL),
  mNumberAttempts(NULL),
  mConstrainedTree(NULL)
{ }


/*!
 *  \brief Initialize a GP constrained sub-tree of a specified depth using the "grow" approach.
 *  \param ioTree Tree containing the sub-tree to initialize.
 *  \param inMinDepth Minimal depth of the sub-tree to initialize.
 *  \param inMaxDepth Maximal depth of the sub-tree to initialize.
 *  \param ioContext Evolutionary context.
 *  \return Generated sub-tree size.
 */
unsigned int GP::StandardMutationOp::initConstrainedSubTreeGrow(GP::Tree& ioTree,
                                                                unsigned int inMinDepth,
                                                                unsigned int inMaxDepth,
                                                                GP::Context& ioContext) const
{
  Beagle_AssertM(inMaxDepth >= inMinDepth);
  Beagle_AssertM(inMinDepth>0);
  GP::PrimitiveSet& lPrimitSet =
    *ioContext.getSystem().getPrimitiveSuperSet()[ioContext.getGenotypeIndex()];
  GP::Primitive::Handle lPrimit = NULL;
  const unsigned int lNodeIndex = ioTree.size();
  for(unsigned int lAttempt=0; lAttempt < mNumberAttempts->getWrappedValue(); lAttempt++) {
    if(inMinDepth > 1) {
      lPrimit = lPrimitSet.selectPrimitiveWithArguments(ioContext.getSystem());
      if(!lPrimit) {
        std::string lMessage = "There is no branch (primitive with arguments) in the ";
        lMessage += uint2str(ioContext.getGenotypeIndex());
        lMessage += "th primitive set!";
        throw ValidationException(lMessage);
      }
    }
    else if(inMaxDepth == 1) {
      lPrimit = lPrimitSet.selectPrimitiveWithoutArgument(ioContext.getSystem());
      if(!lPrimit) {
        std::string lMessage = "There is no leaf (primitive without arguments) in the ";
        lMessage += uint2str(ioContext.getGenotypeIndex());
        lMessage += "th primitive set!";
        throw ValidationException(lMessage);
      }
    }
    else {
      lPrimit = lPrimitSet.selectPrimitive(ioContext.getSystem());
      if(!lPrimit) {
        std::string lMessage = "There is no primitive in the ";
        lMessage += uint2str(ioContext.getGenotypeIndex());
        lMessage += "th primitive set!";
        throw ValidationException(lMessage);
      }
    }
    lPrimit = lPrimit->giveReference(ioContext);
    ioTree.push_back(GP::Node(lPrimit, 0));
    ioContext.pushCallStack(lNodeIndex);
    if(lPrimit->validate(ioContext)) {
      unsigned int lSubTreeSize = 1;
      unsigned int lMinDepth = (inMinDepth > 1) ? (inMinDepth-1) : 1;
      bool lGoodInit = true;
      for(unsigned int i=0; i<lPrimit->getNumberArguments(); i++) {
        unsigned int lArgSubTreeSize =
          initConstrainedSubTreeGrow(ioTree, lMinDepth, inMaxDepth-1, ioContext);
        if(lArgSubTreeSize == 0) {
          for(unsigned int j=1; j<lSubTreeSize; j++) ioTree.pop_back();
          lGoodInit = false;
          break;
        }
        lSubTreeSize += lArgSubTreeSize;
      }
      if(lGoodInit) {
        ioContext.popCallStack();
        ioTree[lNodeIndex].mSubTreeSize = lSubTreeSize;
        return lSubTreeSize;
      }
    }
    ioContext.popCallStack();
    ioTree.pop_back();
  }
  return 0;  // Could not initialize this node correctly, backtracking instead.
}


/*!
 *  \brief Initialize the GP standard mutation operator.
 *  \param ioSystem System of the evolution.
 */
void GP::StandardMutationOp::initialize(Beagle::System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("gp.stdmut.proba")) {
    mMutationProba = castHandleT<Float>(ioSystem.getRegister()["gp.stdmut.proba"]);
  } else {
    mMutationProba = new Float(0.05);
    Register::Description lProbaDescription(
      "Individual shrink mutation proba.",
      "Float",
      "0.05",
      "Single individual shrink mutation probability for a generation."
    );
    ioSystem.getRegister().addEntry("gp.stdmut.proba", mMutationProba, lProbaDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.shrinkmut.treeproba")) {
    mGeneMutateProba = castHandleT<Float>(ioSystem.getRegister()["gp.shrinkmut.treeproba"]);
  } else {
    mGeneMutateProba = new Float(1.0);
    Register::Description lGeneDescription(
      "Tree shrink mutation proba.",
      "Float",
      "1.0",
      "Mutation probability of a GP tree during an individual shrink mutation."
    );
    ioSystem.getRegister().addEntry("gp.shrinkmut.treeproba", mGeneMutateProba, lGeneDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.maxtreedepth")) {
    mMaxTreeDepth = castHandleT<UInt>(ioSystem.getRegister()["gp.maxtreedepth"]);
  } else {
    mMaxTreeDepth = new UInt(17);
    Register::Description lDescription(
      "Max. depth of trees",
      "UInt",
      "17",
      "Maximum allowed depth of the trees."
    );
    ioSystem.getRegister().addEntry("gp.maxtreedepth", mMaxTreeDepth, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.stdmut.maxdepthreg")) {
    mMaxRegenerationDepth = castHandleT<UInt>(ioSystem.getRegister()["gp.stdmut.maxdepthreg"]);
  } else {
    mMaxRegenerationDepth = new UInt(5);
    Register::Description lDescription(
      "Maximum regeneration depth",
      "UInt",
      "5",
      "Maximum standard mutation regeneration depth."
    );
    ioSystem.getRegister().addEntry("gp.stdmut.maxdepthreg", mMaxRegenerationDepth, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.attempts")) {
    mNumberAttempts = castHandleT<UInt>(ioSystem.getRegister()["gp.attempts"]);
  } else {
    mNumberAttempts = new UInt(50);
    Register::Description lDescription(
      "Number of modification attempts",
      "UInt",
      "50",
      "Number of attempts to modify a tree in a genetic operation before resigning."
    );
    ioSystem.getRegister().addEntry("gp.attempts", mNumberAttempts, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.constrained")) {
    mConstrainedTree = castHandleT<Bool>(ioSystem.getRegister()["gp.constrained"]);
  } else {
    mConstrainedTree = new Bool(false);
    std::string lLongDescrip = "Flag indicates if topologicaly constrained trees are used. ";
    lLongDescrip += "Set this flag true when using strongly-typed GP.";
    Register::Description lDescription(
      "Constrained tree flag",
      "Bool",
      "false",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("gp.constrained", mConstrainedTree, lDescription);
  }
}


/*!
 *  \brief Initialize a GP sub-tree of a specified depth using the "grow" approach.
 *  \param ioTree Tree containing the sub-tree to initialize.
 *  \param inMinDepth Minimal depth of the sub-tree to initialize.
 *  \param inMaxDepth Maximal depth of the sub-tree to initialize.
 *  \param ioContext Evolutionary context.
 *  \return Generated sub-tree size.
 */
unsigned int GP::StandardMutationOp::initSubTreeGrow(GP::Tree& ioTree,
                                                     unsigned int inMinDepth,
                                                     unsigned int inMaxDepth,
                                                     GP::Context& ioContext) const
{
  Beagle_AssertM(inMaxDepth >= inMinDepth);
  Beagle_AssertM(inMinDepth>0);
  GP::PrimitiveSet& lPrimitSet =
    *ioContext.getSystem().getPrimitiveSuperSet()[ioContext.getGenotypeIndex()];
  GP::Primitive::Handle lPrimit = NULL;
  if(inMinDepth > 1) {
    lPrimit = lPrimitSet.selectPrimitiveWithArguments(ioContext.getSystem());
    if(!lPrimit) {
      std::string lMessage = "There is no branch (primitive with arguments) in the ";
      lMessage += uint2str(ioContext.getGenotypeIndex());
      lMessage += "th primitive set!";
      throw ValidationException(lMessage);
    }
  }
  else if(inMaxDepth == 1) {
    lPrimit = lPrimitSet.selectPrimitiveWithoutArgument(ioContext.getSystem());
    if(!lPrimit) {
      std::string lMessage = "There is no leaf (primitive without arguments) in the ";
      lMessage += uint2str(ioContext.getGenotypeIndex());
      lMessage += "th primitive set!";
      throw ValidationException(lMessage);
    }
  }
  else {
    lPrimit = lPrimitSet.selectPrimitive(ioContext.getSystem());
    if(!lPrimit) {
      std::string lMessage = "There is no primitive in the ";
      lMessage += uint2str(ioContext.getGenotypeIndex());
      lMessage += "th primitive set!";
      throw ValidationException(lMessage);
    }
  }
  unsigned int lNodeIndex = ioTree.size();
  ioTree.push_back(GP::Node(lPrimit->giveReference(ioContext),1));
  unsigned int lSubTreeSize = 1;
  unsigned int lMinDepth = (inMinDepth > 1) ? (inMinDepth-1) : 1;
  for(unsigned int i=0; i<ioTree[lNodeIndex].mPrimitive->getNumberArguments(); i++) {
    lSubTreeSize += initSubTreeGrow(ioTree, lMinDepth, inMaxDepth-1, ioContext);
  }
  ioTree[lNodeIndex].mSubTreeSize = lSubTreeSize;
  return lSubTreeSize;
}


/*!
 *  \brief Standard mutate a GP individual.
 *  \param ioIndividual GP individual to standard mutate.
 *  \param ioContext Context of the evolution.
 */
void GP::StandardMutationOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
  GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
  GP::Context& lContext = castObjectT<GP::Context&>(ioContext);
  unsigned int lMaxTreeDepth = mMaxTreeDepth->getWrappedValue();
  unsigned int lMaxRegenerationDepth = mMaxRegenerationDepth->getWrappedValue();
  bool lConstrainedTree = mConstrainedTree->getWrappedValue();
  unsigned int lOldGenotypeIndex = lContext.getGenotypeIndex();
  GP::Tree::Handle lOldGenotypeHandle = lContext.getGenotypeHandle();
  for(unsigned int i=0; i<lIndividual.size(); i++) {
    if(lContext.getSystem().getRandomizer().rollUniform(0.,1.) >=
       mGeneMutateProba->getWrappedValue()) continue;
    GP::Tree::Handle lActualTree = lIndividual[i];
    GP::Tree::Handle lNewTree = castHandleT<GP::Tree>(lIndividual.getTypeAlloc()->allocate());
    unsigned int lChoosenNode =
      lContext.getSystem().getRandomizer().rollInteger(0, lActualTree->size()-1);
    unsigned int lChoosenNodeSubTreeSize = (*lActualTree)[lChoosenNode].mSubTreeSize;
    lNewTree->insert(lNewTree->end(),
                     lActualTree->begin(),
                     lActualTree->begin()+lChoosenNode);
    lContext.setGenotypeIndex(i);
    lContext.setGenotypeHandle(lActualTree);
    lContext.emptyCallStack();
    lActualTree->setContextToNode(lChoosenNode, lContext);
    lContext.popCallStack();
    unsigned int lTreeDepth =
      lContext.getSystem().getRandomizer().rollInteger(1, lMaxRegenerationDepth);
    lTreeDepth = Beagle_MinM(lMaxTreeDepth - lContext.getCallStackSize(), lTreeDepth);
    lIndividual[i] = lNewTree;
    lContext.setGenotypeHandle(lNewTree);
    if(lConstrainedTree) {
      unsigned int lAttempt=0;
      for(; lAttempt < mNumberAttempts->getWrappedValue(); lAttempt++) {
        if(initConstrainedSubTreeGrow(*lNewTree, 1, lTreeDepth, lContext) != 0) break;
      }
      if(lAttempt == mNumberAttempts->getWrappedValue()) {
        lIndividual[i] = lActualTree;
        continue;
      }
    }
    else initSubTreeGrow(*lNewTree, 1, lTreeDepth, lContext);
    lNewTree->insert(lNewTree->end(),
                     lActualTree->begin()+lChoosenNode+lChoosenNodeSubTreeSize,
                     lActualTree->end());
    unsigned int lDiffSize =
      (*lActualTree)[lChoosenNode].mSubTreeSize - (*lNewTree)[lChoosenNode].mSubTreeSize;
    for(unsigned int l=0; l<lContext.getCallStackSize(); l++) {
      (*lNewTree)[lContext.getCallStackElement(l)].mSubTreeSize -= lDiffSize;
    }
  }
  lContext.setGenotypeIndex(lOldGenotypeIndex);
  lContext.setGenotypeHandle(lOldGenotypeHandle);
}

