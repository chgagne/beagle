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
 *  \file   beagle/GP/src/InitFullConstrainedOp.cpp
 *  \brief  Source code of class GP::InitFullConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:47 $
 */

#include <sstream>

#include "beagle/GP/InitFullConstrainedOp.hpp"
#include "beagle/InternalException.hpp"
#include "beagle/RunTimeException.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/XMLStreamer.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/GP/Context.hpp"


using namespace Beagle;


/*!
 *  \brief Construct a constrained GP tree "full" intialization operator.
 *  \param inName Name of the operator.
 */
GP::InitFullConstrainedOp::InitFullConstrainedOp(std::string inName) :
  InitFullOp(inName),
  mNumberAttempts(NULL)
{ }


/*!
 *  \brief Initialize a GP constrained sub-tree of a specified depth using the "full" approach.
 *  \param ioTree Tree containing the sub-tree to initialize.
 *  \param inSubTreeDepth Depth of the sub-tree to initialize.
 *  \param ioContext Evolutionary context.
 *  \return Generated sub-tree size.
 */
unsigned int GP::InitFullConstrainedOp::initConstrainedSubTreeFull(GP::Tree& ioTree,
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
        throw Beagle_RunTimeExceptionM(lMessage);
      }
    }
    else {
      lPrimit = lPrimitSet.selectPrimitiveWithArguments(ioContext.getSystem());
      if(!lPrimit) {
        std::string lMessage = "There is no branch (primitive with arguments) in the ";
        lMessage += uint2ordinal(ioContext.getGenotypeIndex());
        lMessage += " primitive set!";
        throw Beagle_RunTimeExceptionM(lMessage);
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
 *  \brief Initialize the GP "full" intialization operator.
 *  \param ioSystem System of the evolution.
 */
void GP::InitFullConstrainedOp::initialize(Beagle::System& ioSystem)
{
  InitFullOp::initialize(ioSystem);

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
}


/*!
 *  \brief Initialize a constrained GP tree of a specified depth using the "full" approach.
 *  \param outTree Tree to initialize.
 *  \param inTreeDepth Depth of the tree to initialize.
 *  \param ioContext Evolutionary context.
 */
void GP::InitFullConstrainedOp::initTreeFull(GP::Tree& outTree,
                                             unsigned int inTreeDepth,
                                             GP::Context& ioContext) const
{
  Beagle_AssertM(inTreeDepth>0);
  outTree.resize(0);
  ioContext.emptyCallStack();
  while(initConstrainedSubTreeFull(outTree, inTreeDepth, ioContext) == 0);
}
