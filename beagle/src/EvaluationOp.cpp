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
 *  \file   beagle/src/EvaluationOp.cpp
 *  \brief  Source code of class EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.16 $
 *  $Date: 2002/11/15 04:12:23 $
 */

#include <string>

#include "beagle/EvaluationOp.hpp"
#include "beagle/IOException.hpp"
#include "beagle/PipedOutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new evaluation operator.
 *  \param inName Name of the operator.
 */
EvaluationOp::EvaluationOp(std::string inName) :
  Operator(inName),
  mHOFSize(NULL)
{ }


/*!
 *  \brief Initialize the parameters evaluation operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void EvaluationOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ec.hof.size")) {
    mHOFSize =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.hof.size"));
  } else {
    mHOFSize = new UInt(1);
    std::string lLongDescript = "Number of individuals kept in each deme's hall-of-fame ";
    lLongDescript += "(best individuals so far). Note that a hall-of-fame contains only ";
    lLongDescript += "copies of the best individuals so far and is not used by the evolution ";
    lLongDescript += "process.";
    Register::Description lDescription(
      "Hall-of-fame size",
      "UInt",
      "1",
      lLongDescript
    );
    ioSystem.getRegister().addEntry("ec.hof.size", mHOFSize, lDescription);
  }
}


/*!
 *  \brief Apply the evaluation process on the invalid individuals of the deme.
 *  \param ioDeme Deme to process.
 *  \param ioContext Context of the evolution.
 */
void EvaluationOp::operate(Deme& ioDeme, Context& ioContext)
{
  Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
  unsigned int lOldIndividualIndex = ioContext.getIndividualIndex();
  for(unsigned int i=0; i<ioDeme.size(); i++) {
    if((ioDeme[i]->getFitness() == NULL) ||
       (ioDeme[i]->getFitness()->isValid() == false)) {
      ioContext.setIndividualIndex(i);
      ioContext.setIndividualHandle(ioDeme[i]);
      ioDeme[i]->setFitness(evaluate(*ioDeme[i], ioContext));
      ioDeme[i]->getFitness()->setValid();
    }
  }
  ioContext.setIndividualIndex(lOldIndividualIndex);
  ioContext.setIndividualHandle(lOldIndividualHandle);
  if(mHOFSize != NULL) ioDeme.updateHallOfFame(mHOFSize->getWrappedValue());
}


/*!
 *  \brief Test the fitness of a given individual.
 *  \param inIndividual Handle to the individual to test.
 *  \param ioSystem Handle to the system to use to test the individual.
 *  \param inVerbose If true some detail about the test is given in the ioOS stream.
 *  \param ioOS I/O stream containing the output of the evaluation (when verbose is true).
 *
 *  This method is provided to test some individuals after an evolution. Set inVerbose to true to
 *  get details about the evaluation.
 */
Fitness::Handle EvaluationOp::test(Individual::Handle inIndividual, System::Handle ioSystem,
                                   bool inVerbose, std::ostream& ioOS)
{
  if(inVerbose) {
    ioOS << "Testing the following individual:" << std::endl;
    PipedOutputStream lPipedOS(ioOS);
    lPipedOS << *inIndividual << "\n";
  }
  Context::Alloc::Handle lContextAlloc =
    castHandleT<Context::Alloc>(ioSystem->getContextAllocatorHandle());
  Context::Handle lContext = castHandleT<Context>(lContextAlloc->allocate());
  lContext->setSystemHandle(ioSystem);
  lContext->setIndividualHandle(inIndividual);
  if(inVerbose) {
    ioOS << "Evaluating the new fitness of the individual..." << std::flush;
  }
  Fitness::Handle lFitness = evaluate(*inIndividual, *lContext);
  if(inVerbose) {
    ioOS << "done" << std::endl;
    ioOS << "New fitness of the evaluated individual:" << std::endl << std::flush;
    PipedOutputStream lPipedOS(ioOS);
    lPipedOS << *lFitness << "\n";
  }
  return lFitness;
}

