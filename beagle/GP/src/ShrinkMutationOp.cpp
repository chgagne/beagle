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
 *  \file    beagle/GP/src/ShrinkMutationOp.cpp
 *  \brief   Source code of class GP::ShrinkMutationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 21:09:17 $
 */

#include <algorithm>
#include <string>

#include "beagle/GP/ShrinkMutationOp.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveSet.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/System.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP shrink mutation operator.
 *  \param inName Name of the operator.
 */
GP::ShrinkMutationOp::ShrinkMutationOp(std::string inName) :
  Beagle::MutationOp(inName),
  mGeneMutateProba(NULL),
  mNumberAttempts(NULL),
  mConstrainedTree(NULL)
{ }


/*!
 *  \brief Initialize the GP swap mutation operator.
 *  \param ioSystem System of the evolution.
 */
void GP::ShrinkMutationOp::initialize(Beagle::System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered(std::string("gp.shrinkmut.proba"))) {
    mMutationProba =
      castHandleT<Float>(ioSystem.getRegister().getEntry(std::string("gp.shrinkmut.proba")));
  } else {
    mMutationProba = new Float(0.05);
    Register::Description lProbaDescription(
      std::string("Individual shrink mutation proba."),
      std::string("Float"),
      std::string("0.05"),
      std::string("Single individual shrink mutation probability for a generation.")
    );
    ioSystem.getRegister().addEntry(std::string("gp.shrinkmut.proba"),
                                    mMutationProba, lProbaDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("gp.shrinkmut.treeproba"))) {
    mGeneMutateProba = castHandleT<Float>(
      ioSystem.getRegister().getEntry(std::string("gp.shrinkmut.treeproba")));
  } else {
    mGeneMutateProba = new Float(1.0);
    Register::Description lGeneDescription(
      std::string("Tree shrink mutation proba."),
      std::string("Float"),
      std::string("1.0"),
      std::string("Mutation probability of a GP tree during an individual shrink mutation.")
    );
    ioSystem.getRegister().addEntry(std::string("gp.shrinkmut.treeproba"),
                                    mGeneMutateProba, lGeneDescription);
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
 *  \brief Shrink mutate a GP individual.
 *  \param ioIndividual GP individual to shrink mutate.
 *  \param ioContext Context of the evolution.
 */
void GP::ShrinkMutationOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
  GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
  GP::Context& lContext = castObjectT<GP::Context&>(ioContext);
  unsigned int lNumberAttempts = mNumberAttempts->getWrappedValue();
  bool lConstrainedTree = mConstrainedTree->getWrappedValue();
  GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
  unsigned int lOldTreeIndex = lContext.getGenotypeIndex();
  for(unsigned int i=0; i<lIndividual.size(); i++) {
    if(lContext.getSystem().getRandomizer().rollUniform(0.,1.) >=
       mGeneMutateProba->getWrappedValue()) continue;
    GP::Tree::Handle lActualTree = lIndividual[i];
    if(lActualTree->size() < 2) continue;
    lIndividual[i] = castHandleT<GP::Tree>(lIndividual.getTypeAlloc()->allocate());
    for(unsigned int lAttempt=0; lAttempt<lNumberAttempts; lAttempt++) {
      unsigned int lChoosenNode =
        lContext.getSystem().getRandomizer().rollInteger(0, lActualTree->size()-1);
      while((*lActualTree)[lChoosenNode].mPrimitive->getNumberArguments() == 0) {
        lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lActualTree->size()-1);
      }
      lIndividual[i]->clear();
      lIndividual[i]->insert(lIndividual[i]->end(),
                             lActualTree->begin(),
                             lActualTree->begin()+lChoosenNode);
      unsigned int lChoosenArg =
        lContext.getSystem().getRandomizer().rollInteger(0,
          (*lActualTree)[lChoosenNode].mPrimitive->getNumberArguments()-1);
      unsigned int lChoosenArgIndex = lChoosenNode + 1;
      for(unsigned int k=0; k<lChoosenArg; k++) {
        lChoosenArgIndex += (*lActualTree)[lChoosenArgIndex].mSubTreeSize;
      }
      unsigned int lChoosenArgSubTreeSize = (*lActualTree)[lChoosenArgIndex].mSubTreeSize;
      lIndividual[i]->insert(lIndividual[i]->end(),
                             lActualTree->begin()+lChoosenArgIndex,
                             lActualTree->begin()+lChoosenArgIndex+lChoosenArgSubTreeSize);
      unsigned int lChoosenNodeSubTreeSize = (*lActualTree)[lChoosenNode].mSubTreeSize;
      lIndividual[i]->insert(lIndividual[i]->end(),
                             lActualTree->begin()+lChoosenNode+lChoosenNodeSubTreeSize,
                             lActualTree->end());
      lActualTree->setContextToNode(lChoosenNode, lContext);
      unsigned int lDiffSize =
        (*lActualTree)[lChoosenNode].mSubTreeSize - (*lActualTree)[lChoosenArgIndex].mSubTreeSize;
      for(unsigned int l=0; l<(lContext.getCallStackSize()-1); l++) {
        (*lIndividual[i])[lContext.getCallStackElement(l)].mSubTreeSize -= lDiffSize;
      }
      if(lConstrainedTree) {
        lContext.setGenotypeHandle(lIndividual[i]);
        lContext.setGenotypeIndex(i);
        if(lIndividual[i]->validateSubTree(lChoosenNode, lContext)) break;
        else {
          if(lAttempt == (lNumberAttempts-1)) lIndividual[i] = lActualTree;
          continue;
        }
      }
      else break;
    }
  }
  lContext.setGenotypeHandle(lOldTreeHandle);
  lContext.setGenotypeIndex(lOldTreeIndex);
}

