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
 *  \file   beagle/src/SteadyStateOp.cpp
 *  \brief  Source code of class SteadyStateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.19 $
 *  $Date: 2003/03/20 16:40:58 $
 */

#include "beagle/SteadyStateOp.hpp"
#include "beagle/System.hpp"
#include "beagle/Register.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a steady state operator.
 *  \param inSelectionOp Selection operator to use in the steady-state.
 *  \param inName Name of the operator.
 */
SteadyStateOp::SteadyStateOp(EvaluationOp::Handle inEvaluationOp,
                             SelectionOp::Handle inSelectionOp,
                             std::string inName) :
  Operator(inName),
  mEvaluationOp(inEvaluationOp),
  mSelectionOp(inSelectionOp),
  mReproductionProba(NULL)
{ }


/*!
 *  \brief Initialize the if-then-else operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void SteadyStateOp::initialize(System& ioSystem)
{
  Register& lRegister = ioSystem.getRegister();
  for(unsigned int i=0; i<mCrossoverOpSet.size(); i++) {
    if(lRegister.isOperatorRegistered(mCrossoverOpSet[i]->getName()) == false) {
      lRegister.addOperator(mCrossoverOpSet[i]);
      mCrossoverOpSet[i]->initialize(ioSystem);
    }
  }
  for(unsigned int j=0; j<mMutationOpSet.size(); j++) {
    if(lRegister.isOperatorRegistered(mMutationOpSet[j]->getName()) == false) {
      lRegister.addOperator(mMutationOpSet[j]);
      mMutationOpSet[j]->initialize(ioSystem);
    }
  }
  if(lRegister.isOperatorRegistered(mSelectionOp->getName()) == false) {
    lRegister.addOperator(mSelectionOp);
    mSelectionOp->initialize(ioSystem);
  }
  if(lRegister.isOperatorRegistered(mEvaluationOp->getName()) == false) {
    lRegister.addOperator(mEvaluationOp);
    mEvaluationOp->initialize(ioSystem);
  }

  if(ioSystem.getRegister().isRegistered("ec.ss.repro.proba")) {
    mReproductionProba =
      castHandleT<Float>(ioSystem.getRegister().getEntry("ec.ss.repro.proba"));
  } else {
    mReproductionProba = new Float((float)0.1);
    Register::Description lDescription(
      "Steady-state reproduction proba.",
      "Float",
      "0.1",
      "Steady-state reproduction probability."
    );
    ioSystem.getRegister().addEntry("ec.ss.repro.proba", mReproductionProba, lDescription);
  }
}


/*!
 *  Insert your operators before the initialization!
 *  \brief Insert an operator in the crossover operators set of the steady-state operator.
 *  \param inCrossoverOp Crossover operator inserted.
 *  \throw AssertException If the operator handle given is NULL.
 */
void SteadyStateOp::insertCrossoverOp(CrossoverOp::Handle inCrossoverOp)
{
  Beagle_NonNullPointerAssertM(inCrossoverOp);
  mCrossoverOpSet.push_back(inCrossoverOp);
}


/*!
 *  Insert your operators before the initialization!
 *  \brief Insert an operator in the mutation operators set of the steady-state operator.
 *  \param inMutationOp Mutation operator inserted.
 *  \throw AssertException If the operator handle given is NULL.
 */
void SteadyStateOp::insertMutationOp(MutationOp::Handle inMutationOp)
{
  Beagle_NonNullPointerAssertM(inMutationOp);
  mMutationOpSet.push_back(inMutationOp);
}


/*!
 *  Sum of the operator probability can be different from 1.0. If there are not equal to 1.0,
 *  then the number of individuals treated will be a ratio (equal to the sum of op. probabilities)
 *  of the populatio size.
 *
 *  \brief Apply the steady-state operation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void SteadyStateOp::operate(Deme& ioDeme, Context& ioContext)
{
  UInt::Handle lHOFSize = NULL;
  if(ioContext.getSystem().getRegister().isRegistered("ec.hof.size")) {
    lHOFSize = castHandleT<UInt>(ioContext.getSystem().getRegister().getEntry("ec.hof.size"));
  }

  float lProbaSum = mReproductionProba->getWrappedValue();
  std::vector<float> lOperatorsProba;
  lOperatorsProba.push_back(lProbaSum);
  for(unsigned int i=0; i<mCrossoverOpSet.size(); i++) {
    lOperatorsProba.push_back(mCrossoverOpSet[i]->getMatingProbability()->getWrappedValue());
    lProbaSum += lOperatorsProba.back();
  }
  for(unsigned int j=0; j<mMutationOpSet.size(); j++) {
    lOperatorsProba.push_back(mMutationOpSet[j]->getMutationProbability()->getWrappedValue());
    lProbaSum += lOperatorsProba.back();
  }
  for(unsigned int k=0; k<lOperatorsProba.size(); k++) lOperatorsProba[k] /= lProbaSum;

  Context::Handle lContext2 =
    castHandleT<Context>(ioContext.getSystem().getContextAllocator().clone(ioContext));
  Individual::Handle lOldIndivHandle = ioContext.getIndividualHandle();
  unsigned int lOldIndivIndex = ioContext.getIndividualIndex();
  unsigned int lNbIndivTreated = (unsigned int)(lProbaSum *ioDeme.size());
  bool lFlagForTwoCrossover = false;

  for(unsigned int l=0; l<lNbIndivTreated; l++) {
    float lDicedNumber = (float)ioContext.getSystem().getRandomizer().rollUniform(0.0,1.0);
    unsigned int lChoosenOp = 0;
    for(; lChoosenOp<lOperatorsProba.size(); lChoosenOp++) {
      lDicedNumber -= lOperatorsProba[lChoosenOp];
      if(lDicedNumber <= 0.) break;
    }

    // Reproduction
    if(lChoosenOp == 0) {
      unsigned int lChoosenIndiv = mSelectionOp->selectIndividual(ioDeme, ioContext);
      unsigned int lReplacedIndiv =
        ioContext.getSystem().getRandomizer().rollInteger(0, ((unsigned int)ioDeme.size())-1);
      ioDeme.getTypeAlloc()->copyData(*ioDeme[lReplacedIndiv], *ioDeme[lChoosenIndiv]);
    }

    // Crossover
    else if(lChoosenOp <= mCrossoverOpSet.size()) {
      if(lFlagForTwoCrossover == false) {
        lFlagForTwoCrossover = true;
        continue;
      }
      lFlagForTwoCrossover = false;
      unsigned int lMatedIndividual1 = mSelectionOp->selectIndividual(ioDeme, ioContext);
      unsigned int lMatedIndividual2 = mSelectionOp->selectIndividual(ioDeme, ioContext);
      while(lMatedIndividual1 == lMatedIndividual2)
        lMatedIndividual2 = mSelectionOp->selectIndividual(ioDeme, ioContext);
      unsigned int lReplacedIndiv1 =
        ioContext.getSystem().getRandomizer().rollInteger(0, ((unsigned int)ioDeme.size())-1);
      unsigned int lReplacedIndiv2 =
        ioContext.getSystem().getRandomizer().rollInteger(0, ((unsigned int)ioDeme.size())-2);
      if(lReplacedIndiv2 >= lReplacedIndiv1) lReplacedIndiv2++;
      ioDeme.getTypeAlloc()->copyData(*ioDeme[lReplacedIndiv1], *ioDeme[lMatedIndividual1]);
      ioDeme.getTypeAlloc()->copyData(*ioDeme[lReplacedIndiv2], *ioDeme[lMatedIndividual2]);

      ioContext.setIndividualIndex(lReplacedIndiv1);
      ioContext.setIndividualHandle(ioDeme[lReplacedIndiv1]);
      lContext2->setIndividualIndex(lReplacedIndiv2);
      lContext2->setIndividualHandle(ioDeme[lReplacedIndiv2]);
      mCrossoverOpSet[lChoosenOp-1]->mate(*ioDeme[lReplacedIndiv1], ioContext,
                                          *ioDeme[lReplacedIndiv2], *lContext2);
      ioDeme[lReplacedIndiv1]->setFitness(
        mEvaluationOp->evaluate(*ioDeme[lReplacedIndiv1], ioContext)); 
      ioDeme[lReplacedIndiv2]->setFitness(
        mEvaluationOp->evaluate(*ioDeme[lReplacedIndiv2], *lContext2));
      if(lHOFSize != NULL) {
        ioContext.getDeme().updateHOFWithIndividual(lHOFSize->getWrappedValue(),
                                                    *ioDeme[lReplacedIndiv1]);
        ioContext.getDeme().updateHOFWithIndividual(lHOFSize->getWrappedValue(),
                                                    *ioDeme[lReplacedIndiv2]);
      }
    }

    // Mutation
    else {
      unsigned int lMutatedIndividual = mSelectionOp->selectIndividual(ioDeme, ioContext);
      unsigned int lReplacedIndiv =
        ioContext.getSystem().getRandomizer().rollInteger(0, ((unsigned int)ioDeme.size())-1);
      ioDeme.getTypeAlloc()->copyData(*ioDeme[lReplacedIndiv], *ioDeme[lMutatedIndividual]);

      ioContext.setIndividualIndex(lReplacedIndiv);
      ioContext.setIndividualHandle(ioDeme[lReplacedIndiv]);
      MutationOp::Handle lMutationOp = mMutationOpSet[(lChoosenOp-1)-mCrossoverOpSet.size()];
      lMutationOp->mutate(*ioDeme[lReplacedIndiv], ioContext);
      ioDeme[lReplacedIndiv]->setFitness(
        mEvaluationOp->evaluate(*ioDeme[lReplacedIndiv], ioContext));
      if(lHOFSize != NULL) ioContext.getDeme().updateHOFWithIndividual(lHOFSize->getWrappedValue(),
                                                                       *ioDeme[lReplacedIndiv]);   
    }
  }    
  
  ioContext.setIndividualIndex(lOldIndivIndex);
  ioContext.setIndividualHandle(lOldIndivHandle);
}


