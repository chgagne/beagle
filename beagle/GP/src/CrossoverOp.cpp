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
 *  \file   beagle/GP/src/CrossoverOp.cpp
 *  \brief  Source code of class GP::CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.33 $
 *  $Date: 2003/05/28 14:15:36 $
 */

#include <algorithm>
#include <string>

#include "beagle/GP/CrossoverOp.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP crossover operator.
 *  \param inName Name of the operator.
 */
GP::CrossoverOp::CrossoverOp(std::string inName) :
  Beagle::CrossoverOp(inName),
  mDistributionProba(NULL),
  mMaxTreeDepth(NULL),
  mNumberAttempts(NULL),
  mConstrainedTree(NULL)
{ }


/*!
 *  \brief Initialize the GP crossover operator.
 *  \param ioSystem System of the evolution.
 */
void GP::CrossoverOp::initialize(Beagle::System& ioSystem)
{
  Beagle::CrossoverOp::initialize(ioSystem);
  if(ioSystem.getRegister().isRegistered("ec.cx.prob")) {
    ioSystem.getRegister().deleteEntry("ec.cx.prob");
  }
  
  if(ioSystem.getRegister().isRegistered("gp.cx.indpb")) {
    mMatingProba = castHandleT<Float>(ioSystem.getRegister()["gp.cx.indpb"]);
  } else {
    mMatingProba = new Float(float(0.9));
    Register::Description lDescription(
      "Individual crossover probability",
      "Float",
      "0.9",
      "Individual crossover probability at each generation."
    );
    ioSystem.getRegister().addEntry("gp.cx.indpb", mMatingProba, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.cx.distrpb")) {
    mDistributionProba = castHandleT<Float>(ioSystem.getRegister()["gp.cx.distrpb"]);
  } else {
    mDistributionProba = new Float(float(0.9));
    std::string lLongDescrip = "Probability that a crossover point is a branch ";
    lLongDescrip += "(node with sub-trees). Value of 1.0 means that all crossover points are ";
    lLongDescrip += "branches, and value of 0.0 means that all crossover points are leaves.";
    Register::Description lDescription(
      "Crossover distribution probability",
      "Float",
      "0.9",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("gp.cx.distrpb", mDistributionProba, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("gp.tree.maxdepth")) {
    mMaxTreeDepth = castHandleT<UInt>(ioSystem.getRegister()["gp.tree.maxdepth"]);
  } else {
    mMaxTreeDepth = new UInt(17);
    Register::Description lDescription(
      "Maximum tree depth",
      "UInt",
      "17",
      "Maximum allowed depth for the trees."
    );
    ioSystem.getRegister().addEntry("gp.tree.maxdepth", mMaxTreeDepth, lDescription);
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
 *  \brief Mate two GP individuals for a crossover.
 *  \param ioIndiv1   First individual to mate.
 *  \param ioContext1 Evolutionary context of the first individual.
 *  \param ioIndiv2   Second individual to mate.
 *  \param ioContext2 Evolutionary context of the second individual.
 *  \return True if the individuals are effectively mated, false if not.
 */
bool GP::CrossoverOp::mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
                           Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2)
{
  // Initial parameters checks
  Beagle_AssertM(ioIndiv1.size() > 0);
  Beagle_AssertM(ioIndiv1.size() == ioIndiv2.size());
  Beagle_ValidateParameterM(mNumberAttempts->getWrappedValue()>0,"gp.try",">0");

  // Cast method arguments.
  GP::Individual& lIndiv1   = castObjectT<GP::Individual&>(ioIndiv1);
  GP::Individual& lIndiv2   = castObjectT<GP::Individual&>(ioIndiv2);
  GP::Context&    lContext1 = castObjectT<GP::Context&>(ioContext1);
  GP::Context&    lContext2 = castObjectT<GP::Context&>(ioContext2);

  // Get parameters in local values, with the total number of nodes of an individual.
  bool             lMatingDone     = false;
  float            lDistrProba     = mDistributionProba->getWrappedValue();
  unsigned int     lMaxTreeDepth   = mMaxTreeDepth->getWrappedValue();
  GP::Tree::Handle lOldTreeHandle1 = lContext1.getGenotypeHandle();
  unsigned int     lOldTreeIndex1  = lContext1.getGenotypeIndex();
  GP::Tree::Handle lOldTreeHandle2 = lContext2.getGenotypeHandle();
  unsigned int     lOldTreeIndex2  = lContext2.getGenotypeIndex();
  unsigned int     lSizeIndiv1     = 0;
  for(unsigned int i=0; i<lIndiv1.size(); i++) lSizeIndiv1 += lIndiv1[i]->size();

  Beagle_LogDebugM(  
    ioContext1.getSystem().getLogger(),
    "crossover", "Beagle::GP::CrossoverOp",
    std::string("First individual to mate (before GP crossover): ")+
    lIndiv1.serialize()
  );
  Beagle_LogDebugM(
    ioContext1.getSystem().getLogger(),
    "crossover", "Beagle::GP::CrossoverOp",
    std::string("Second individual to mate (before GP crossover): ")+
    lIndiv2.serialize()
  );
  
  // Crossover loop. Try the given number of attempts to mate two individuals.
  for(unsigned int lAttempt=0; lAttempt < mNumberAttempts->getWrappedValue(); lAttempt++) {

    // Choose a node in all the individual node.
    unsigned int lChoosenNode1 =
      lContext1.getSystem().getRandomizer().rollInteger(0, lSizeIndiv1-1);

    // Get the tree in which the choosen node is. Change the global node index to the tree's index.
    unsigned int lChoosenTree = 0;
    for(; lChoosenTree<lIndiv1.size(); lChoosenTree++) {
      if(lChoosenNode1 < lIndiv1[lChoosenTree]->size()) break;
      Beagle_AssertM(lChoosenNode1 >= lIndiv1[lChoosenTree]->size());
      lChoosenNode1 -= lIndiv1[lChoosenTree]->size();
    }
    Beagle_AssertM(lChoosenTree < lIndiv1.size());

    // Choose a type of node (branch or leaf) following the distribution probability and change the
    // node for another node of the same tree if the types mismatch.
    GP::Tree& lTree1 = *lIndiv1[lChoosenTree];
    if(lTree1.size() > 1) {
      bool lTypeNode1 =
        (lContext1.getSystem().getRandomizer().rollUniform(0.0, 1.0) < lDistrProba);
      while((lTree1[lChoosenNode1].mPrimitive->getNumberArguments() != 0) != lTypeNode1) {
        lChoosenNode1 = lContext1.getSystem().getRandomizer().rollInteger(0, lTree1.size()-1);
      }
    }

    // Choose a node in the second individual in the corresponding tree.
    GP::Tree& lTree2 = *lIndiv2[lChoosenTree];
    unsigned int lChoosenNode2 =
      lContext2.getSystem().getRandomizer().rollInteger(0, lTree2.size()-1);

    // Choose a type of node (branch or leaf) following the distribution probability and change the
    // node for another node of the same tree if the types mismatch.
    if(lTree2.size() > 1) {
      bool lTypeNode2 =
        (lContext2.getSystem().getRandomizer().rollUniform(0.0, 1.0) < lDistrProba);
      while((lTree2[lChoosenNode2].mPrimitive->getNumberArguments() != 0) != lTypeNode2) {
        lChoosenNode2 = lContext2.getSystem().getRandomizer().rollInteger(0, lTree2.size()-1);
      }
    }

    // Set the first context to the node of the first tree.
    // Check if depth is ok. Do a new crossover attempt if not.
    lTree1.setContextToNode(lChoosenNode1, lContext1);
    unsigned int lNewDepthTree1 =
      lContext1.getCallStackSize() + lTree2.getTreeDepth(lChoosenNode2) - 1;
    if(lNewDepthTree1 > lMaxTreeDepth) continue;

    // Set the first context to the node of the second tree.
    // Check if depth is ok. Do a new crossover attempt if not.
    lTree2.setContextToNode(lChoosenNode2, lContext2);
    unsigned int lNewDepthTree2 =
      lContext2.getCallStackSize() + lTree1.getTreeDepth(lChoosenNode1) - 1;
    if(lNewDepthTree2 > lMaxTreeDepth) continue;

    // Mate the trees.
    Beagle_LogVerboseM(
      ioContext1.getSystem().getLogger(),
      "crossover", "Beagle::GP::CrossoverOp",
      std::string("Trying to mate the ")+uint2ordinal(lChoosenTree+1)+
      std::string(" trees")
    );
    Beagle_LogVerboseM(
      ioContext1.getSystem().getLogger(),
      "crossover", "Beagle::GP::CrossoverOp",
      std::string("Trying to exchange the ")+uint2ordinal(lChoosenNode1+1)+
      std::string(" node of the first tree with the ")+uint2ordinal(lChoosenNode2+1)+
      std::string(" node of the second tree")
    );
       
    mateTrees(lTree1, lChoosenNode1, lContext1, lTree2, lChoosenNode2, lContext2);

    // If using topologically contrained trees, valid the new trees. If one is not valid,
    // undo the crossover and do a new crossover attempt.
    if(*mConstrainedTree == true) {
      lContext1.setGenotypeHandle(lIndiv1[lChoosenTree]);
      lContext1.setGenotypeIndex(lChoosenTree);
      lContext2.setGenotypeHandle(lIndiv2[lChoosenTree]);
      lContext2.setGenotypeIndex(lChoosenTree);
      if(lTree1.validateSubTree(lChoosenNode1,lContext1) &&
         lTree2.validateSubTree(lChoosenNode2,lContext2)) {
        lMatingDone = true;
        Beagle_LogVerboseM(
          ioContext1.getSystem().getLogger(),
          "crossover", "Beagle::GP::CrossoverOp",
          "GP crossover valid"
        );
        break; // The crossover is valid.
      }
      else {   // Undo crossover.
        Beagle_LogVerboseM(
          ioContext1.getSystem().getLogger(),
          "crossover", "Beagle::GP::CrossoverOp",
          "GP crossover invalid"
        );
        mateTrees(lTree1, lChoosenNode1, lContext1, lTree2, lChoosenNode2, lContext2);
        continue;
      }
    }
    else {
      lMatingDone = true;
      Beagle_LogVerboseM(
        ioContext1.getSystem().getLogger(),
        "crossover", "Beagle::GP::CrossoverOp",
        "GP crossover valid"
      );
      break;   // The crossover is valid.
    }
  }

  // Replace the contexts.
  lContext1.setGenotypeHandle(lOldTreeHandle1);
  lContext1.setGenotypeIndex(lOldTreeIndex1);
  lContext2.setGenotypeHandle(lOldTreeHandle2);
  lContext2.setGenotypeIndex(lOldTreeIndex2);

  if(lMatingDone) {
    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover", "Beagle::GP::CrossoverOp",
      std::string("First individual mated (after GP crossover): ")+
      lIndiv1.serialize()
    );
    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover", "Beagle::GP::CrossoverOp",
      std::string("Second individual mated (after GP crossover): ")+
      lIndiv2.serialize()
    );
  }
  else {
    Beagle_LogVerboseM(
      ioContext1.getSystem().getLogger(),
      "crossover", "Beagle::GP::CrossoverOp",
      "No GP crossover done"
    );
  }
  
  return lMatingDone;
}


/*!
 *  \brief  Mate two GP trees on given points.
 *  \param  ioTree1 First tree to mate.
 *  \param  inNode1 Node index of the croosover point in the first tree to mate.
 *  \param  ioContext1 Evolutionary context relatively to the first tree.
 *  \param  ioTree2 Second tree to mate.
 *  \param  inNode2 Node index of the croosover point in the second tree to mate.
 *  \param  ioContext2 Evolutionary context relatively to the second tree.
 */
void GP::CrossoverOp::mateTrees(GP::Tree& ioTree1, unsigned int inNode1, GP::Context& ioContext1,
                                GP::Tree& ioTree2, unsigned int inNode2, GP::Context& ioContext2)
{
  Beagle_AssertM(&ioTree1 != &ioTree2);
  unsigned int lSwapSize1 = ioTree1[inNode1].mSubTreeSize;
  unsigned int lSwapSize2 = ioTree2[inNode2].mSubTreeSize;
  if(lSwapSize1 <= lSwapSize2) {
    std::swap_ranges<std::vector<GP::Node>::iterator,std::vector<GP::Node>::iterator>(
      ioTree1.begin()+inNode1, ioTree1.begin()+inNode1+lSwapSize1, ioTree2.begin()+inNode2);
    ioTree1.insert(ioTree1.begin()+inNode1+lSwapSize1,
                   ioTree2.begin()+inNode2+lSwapSize1,
                   ioTree2.begin()+inNode2+lSwapSize2);
    ioTree2.erase(ioTree2.begin()+inNode2+lSwapSize1, ioTree2.begin()+inNode2+lSwapSize2);
  }
  else {
    std::swap_ranges<std::vector<GP::Node>::iterator,std::vector<GP::Node>::iterator>(
      ioTree1.begin()+inNode1, ioTree1.begin()+inNode1+lSwapSize2, ioTree2.begin()+inNode2);
    ioTree2.insert(ioTree2.begin()+inNode2+lSwapSize2,
                   ioTree1.begin()+inNode1+lSwapSize2,
                   ioTree1.begin()+inNode1+lSwapSize1);
    ioTree1.erase(ioTree1.begin()+inNode1+lSwapSize2, ioTree1.begin()+inNode1+lSwapSize1);
  }
  int lDiffSize = lSwapSize1 - lSwapSize2;
  for(unsigned int i=0; i<(ioContext1.getCallStackSize()-1); i++)
    ioTree1[ioContext1.getCallStackElement(i)].mSubTreeSize -= lDiffSize;
  for(unsigned int j=0; j<(ioContext2.getCallStackSize()-1); j++)
    ioTree2[ioContext2.getCallStackElement(j)].mSubTreeSize += lDiffSize;
}

