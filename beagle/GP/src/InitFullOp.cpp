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
 *  \file   beagle/GP/src/InitFullOp.cpp
 *  \brief  Source code of class GP::InitFullOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.34 $
 *  $Date: 2003/05/28 14:15:36 $
 */

#include <sstream>

#include "beagle/GP/InitFullOp.hpp"
#include "beagle/InternalException.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/PipedOutputStream.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/GP/Context.hpp"


using namespace Beagle;


/*!
 *  \brief Construct a GP "full" intialization operator.
 *  \param inName Name of the operator.
 */
GP::InitFullOp::InitFullOp(std::string inName) :
  Beagle::InitializationOp(inName),
  mMaxTreeDepth(NULL),
  mMinTreeDepth(NULL),
  mNumberAttempts(NULL),
  mConstrainedTree(NULL)
{ }


/*!
 *  \brief Initialize a GP constrained sub-tree of a specified depth using the "full" approach.
 *  \param ioTree Tree containing the sub-tree to initialize.
 *  \param inSubTreeDepth Depth of the sub-tree to initialize.
 *  \param ioContext Evolutionary context.
 *  \return Generated sub-tree size.
 */
unsigned int GP::InitFullOp::initConstrainedSubTreeFull(GP::Tree& ioTree,
                                                        unsigned int inSubTreeDepth,
                                                        GP::Context& ioContext) const
{
  Beagle_AssertM(inSubTreeDepth>0);
  
  GP::PrimitiveSet& lPrimitSet =
    *ioContext.getSystem().getPrimitiveSuperSet()[ioContext.getGenotypeIndex()];
  GP::Primitive::Handle lPrimit = NULL;
  const unsigned int lNodeIndex = ioTree.size();
  for(unsigned int lAttempt=0; lAttempt < mNumberAttempts->getWrappedValue(); lAttempt++) {
    if(inSubTreeDepth == 1) {
      lPrimit = lPrimitSet.selectPrimitiveWithoutArgument(ioContext.getSystem());
      if(!lPrimit) {
        std::string lMessage = "There is no leaf (primitive without arguments) in the ";
        lMessage += uint2ordinal(ioContext.getGenotypeIndex());
        lMessage += " primitive set!";
        throw ValidationException(lMessage);
      }
    }
    else {
      lPrimit = lPrimitSet.selectPrimitiveWithArguments(ioContext.getSystem());
      if(!lPrimit) {
        std::string lMessage = "There is no branch (primitive with arguments) in the ";
        lMessage += uint2ordinal(ioContext.getGenotypeIndex());
        lMessage += " primitive set!";
        throw ValidationException(lMessage);
      }
    }
    lPrimit = lPrimit->giveReference(ioContext);
    ioTree.push_back(GP::Node(lPrimit, 0));
    ioContext.pushCallStack(lNodeIndex);
    if(lPrimit->validate(ioContext)) {
      unsigned int lSubTreeSize = 1;
      bool lGoodInit = true;
      for(unsigned int i=0; i<lPrimit->getNumberArguments(); i++) {
        unsigned int lArgSubTreeSize =
          initConstrainedSubTreeFull(ioTree, inSubTreeDepth-1, ioContext);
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
  return 0; // Could not initialize this node correctly, backtracking instead.
}


/*!
 *  \brief Initialize a constrained GP tree of a specified depth using the "full" approach.
 *  \param outTree Tree to initialize.
 *  \param inTreeDepth Depth of the tree to initialize.
 *  \param ioContext Evolutionary context.
 */
void GP::InitFullOp::initConstrainedTreeFull(GP::Tree& outTree,
                                             unsigned int inTreeDepth,
                                             GP::Context& ioContext) const
{
  Beagle_AssertM(inTreeDepth>0);
  outTree.resize(0);
  ioContext.emptyCallStack();
  while(initConstrainedSubTreeFull(outTree, inTreeDepth, ioContext) == 0);
}


/*!
 *  \brief Initialize the GP "full" intialization operator.
 *  \param ioSystem System of the evolution.
 */
void GP::InitFullOp::initialize(Beagle::System& ioSystem)
{
  Beagle::InitializationOp::initialize(ioSystem);

  if(ioSystem.getRegister().isRegistered("gp.init.maxdepth")) {
    mMaxTreeDepth = castHandleT<UInt>(ioSystem.getRegister()["gp.init.maxdepth"]);
  } else {
    mMaxTreeDepth = new UInt(5);
    Register::Description lDescription(
      "Maximum initial tree depth",
      "UInt",
      "5",
      "Maximum depth for newly initialized trees."
    );
    ioSystem.getRegister().addEntry("gp.init.maxdepth", mMaxTreeDepth, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.init.mindepth")) {
    mMinTreeDepth = castHandleT<UInt>(ioSystem.getRegister()["gp.init.mindepth"]);
  } else {
    mMinTreeDepth = new UInt(2);
    Register::Description lDescription(
      "Minimum initial tree depth",
      "UInt",
      "2",
      "Minimum depth for newly initialized trees."
    );
    ioSystem.getRegister().addEntry("gp.init.mindepth", mMinTreeDepth, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.try")) {
    mNumberAttempts = castHandleT<UInt>(ioSystem.getRegister()["gp.try"]);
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
    mConstrainedTree = castHandleT<Bool>(ioSystem.getRegister()["gp.stronglytyped"]);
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
 *  \brief Initialize the trees of an individual using the "half-and-half" approach.
 *  \param outIndividual Individual to initialize.
 *  \param ioContext Evolution context.
 *  \throw Beagle::ValidationException If the min/max depths are incorrectly set.
 */
void GP::InitFullOp::initIndividual(Beagle::Individual& outIndividual, Beagle::Context& ioContext)
{
#ifndef BEAGLE_NDEBUG
  if(*mMinTreeDepth > *mMaxTreeDepth) {
    std::string lMessage = "GP::InitFullOp::initIndividual: Minimum tree depth is superior to the ";
    lMessage += "maximum tree depth. Could not initialize the individuals!";
    throw Beagle::ValidationException(lMessage);
  }
#endif // BEAGLE_NDEBUG
  Beagle_ValidateParameterM(mMinTreeDepth->getWrappedValue()>0,"gp.init.mindepth",">0");

  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "initialization", "Beagle::GP::InitFullOp",
    std::string("Initializing \'full\' method the ")+
    uint2ordinal(ioContext.getIndividualIndex()+1)+" individual"
  );
  
  GP::Individual& lIndividual = castObjectT<GP::Individual&>(outIndividual);
  GP::Context& lContext = castObjectT<GP::Context&>(ioContext);

  lIndividual.resize(lContext.getSystem().getPrimitiveSuperSet().size());
  GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
  unsigned int lOldTreeIndex = lContext.getGenotypeIndex();
  for(unsigned int i=0; i<lIndividual.size(); i++) {
    lContext.setGenotypeHandle(lIndividual[i]);
    lContext.setGenotypeIndex(i);
    unsigned int lTreeDepth =
      lContext.getSystem().getRandomizer().rollInteger(mMinTreeDepth->getWrappedValue(),
                                                       mMaxTreeDepth->getWrappedValue());
    Beagle_LogVerboseM(
      ioContext.getSystem().getLogger(),
      "initialization", "Beagle::GP::InitFullOp",
      std::string("Initializing \'full\' method the ")+
      uint2ordinal(i+1)+std::string(" tree with depth ")+uint2str(lTreeDepth)
    );
    
    if(mConstrainedTree->getWrappedValue())
      initConstrainedTreeFull(*lIndividual[i], lTreeDepth, lContext);
    else initTreeFull(*lIndividual[i], lTreeDepth, lContext);
  }

  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "initialization", "Beagle::GP::InitFullOp",
    std::string("Initialized individual: ")+lIndividual.serialize()
  );
      
  lContext.setGenotypeIndex(lOldTreeIndex);
  lContext.setGenotypeHandle(lOldTreeHandle);
}


/*!
 *  \brief Initialize a GP sub-tree of a specified depth using the "full" approach.
 *  \param ioTree Tree containing the sub-tree to initialize.
 *  \param inSubTreeDepth Depth of the sub-tree to initialize.
 *  \param ioContext Evolutionary context.
 *  \return Generated sub-tree size.
 */
unsigned int GP::InitFullOp::initSubTreeFull(GP::Tree& ioTree,
                                             unsigned int inSubTreeDepth,
                                             GP::Context& ioContext) const
{
  Beagle_AssertM(inSubTreeDepth>0);
  GP::PrimitiveSet& lPrimitSet =
    *ioContext.getSystem().getPrimitiveSuperSet()[ioContext.getGenotypeIndex()];
  GP::Primitive::Handle lPrimit = NULL;
  if(inSubTreeDepth == 1) {
    lPrimit = lPrimitSet.selectPrimitiveWithoutArgument(ioContext.getSystem());
    if(!lPrimit) {
      std::string lMessage = "There is no leaf (primitive without argument) in the ";
      lMessage += uint2ordinal(ioContext.getGenotypeIndex()+1);
      lMessage += " primitive set!";
      throw ValidationException(lMessage);
    }
  }
  else {
    lPrimit = lPrimitSet.selectPrimitiveWithArguments(ioContext.getSystem());
    if(!lPrimit) {
      std::string lMessage = "There is no branch (primitive with arguments) in the ";
      lMessage += uint2ordinal(ioContext.getGenotypeIndex()+1);
      lMessage += " primitive set!";
      throw ValidationException(lMessage);
    }
  }
  unsigned int lNodeIndex = ioTree.size();
  ioTree.push_back(GP::Node(lPrimit->giveReference(ioContext),0));
  unsigned int lSubTreeSize = 1;
  for(unsigned int i=0; i<ioTree[lNodeIndex].mPrimitive->getNumberArguments(); i++) {
    lSubTreeSize += initSubTreeFull(ioTree, inSubTreeDepth-1, ioContext);
  }
  ioTree[lNodeIndex].mSubTreeSize = lSubTreeSize;
  return lSubTreeSize;
}


/*!
 *  \brief Initialize a GP tree of a specified depth using the "full" approach.
 *  \param outTree Tree to initialize.
 *  \param inTreeDepth Depth of the tree to initialize.
 *  \param ioContext Evolutionary context.
 */
void GP::InitFullOp::initTreeFull(GP::Tree& outTree,
                                  unsigned int inTreeDepth,
                                  GP::Context& ioContext) const
{
  Beagle_AssertM(inTreeDepth>0);
  outTree.resize(0);
  ioContext.emptyCallStack();
  initSubTreeFull(outTree, inTreeDepth, ioContext);
}
