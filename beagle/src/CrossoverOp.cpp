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
 *  \file   beagle/src/CrossoverOp.cpp
 *  \brief  Source code of class CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.24 $
 *  $Date: 2003/05/28 14:15:37 $
 */

#include <vector>
#include <algorithm>
 
#include "beagle/CrossoverOp.hpp"
#include "beagle/Deme.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a plain new crossover operator.
 *  \param inName Name of the crossover operator.
 */
CrossoverOp::CrossoverOp(std::string inName) :
  Operator(inName),
  mMatingProba(NULL)
{ }


/*!
 *  \brief Initialize the crossover operator.
 *  \param ioSystem Reference to the system to use for the initialization.
 */
void CrossoverOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ec.cx.prob")) {
    mMatingProba =
      castHandleT<Float>(ioSystem.getRegister().getEntry("ec.cx.prob"));
  } else {
    mMatingProba = new Float(0.5);
    Register::Description lDescription(
      "Individual crossover probability",
      "Float",
      "0.5",
      "Single individual crossover probability for a generation."
    );
    ioSystem.getRegister().addEntry("ec.cx.prob", mMatingProba, lDescription);
  }
}


/*!
 *  \brief Apply the crossover operation on the deme.
 *  \param ioDeme Current deme of individuals to mate.
 *  \param ioContext Context of the evolution.
 */
void CrossoverOp::operate(Deme& ioDeme, Context& ioContext)
{
  Beagle_ValidateParameterM(mMatingProba->getWrappedValue()>=0.0, "ec.cx.prob", "<0");

  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "crossover", "Beagle::CrossoverOp",
    std::string("Mating individuals of the ")+
    uint2ordinal(ioContext.getDemeIndex()+1)+" deme"
  );
  Beagle_LogVerboseM(
    ioContext.getSystem().getLogger(),
    "crossover", "Beagle::CrossoverOp",
    std::string("Mating individuals with probability ")+
    dbl2str(mMatingProba->getWrappedValue())
  );
  
  Context::Handle lContext2 =
    castObjectT<Context*>(ioContext.getSystem().getContextAllocator().clone(ioContext));
  Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
  unsigned int lOldIndividualIndex = ioContext.getIndividualIndex();

  std::vector<unsigned int> lMateVector;
  for(unsigned int i=0; i<ioDeme.size(); i++) {
    if(ioContext.getSystem().getRandomizer().rollUniform() <= mMatingProba->getWrappedValue()) {
      lMateVector.push_back(i);
    }
  }

  std::random_shuffle(lMateVector.begin(), lMateVector.end(),
                      ioContext.getSystem().getRandomizer());
  if((lMateVector.size() % 2) != 0) lMateVector.pop_back();
               
  for(unsigned int j=0; j<lMateVector.size(); j+=2) {
    unsigned int lFirstMate  = lMateVector[j];
    unsigned int lSecondMate = lMateVector[j+1];
    ioContext.setIndividualIndex(lFirstMate);
    ioContext.setIndividualHandle(ioDeme[lFirstMate]);
    lContext2->setIndividualIndex(lSecondMate);
    lContext2->setIndividualHandle(ioDeme[lSecondMate]);
    
    Beagle_LogVerboseM(
      ioContext.getSystem().getLogger(),
      "crossover", "Beagle::CrossoverOp",
      std::string("Mating the ")+uint2ordinal(lFirstMate+1)+
      std::string(" individual with the ")+uint2ordinal(lSecondMate+1)+" individual"
    );

    bool lMated = mate(*ioDeme[lFirstMate], ioContext, *ioDeme[lSecondMate], *lContext2);
    if(lMated && (ioDeme[lFirstMate]->getFitness() != NULL))
      ioDeme[lFirstMate]->getFitness()->setInvalid();
    if(lMated && (ioDeme[lSecondMate]->getFitness() != NULL))
      ioDeme[lSecondMate]->getFitness()->setInvalid();
  }
  
  ioContext.setIndividualIndex(lOldIndividualIndex);
  ioContext.setIndividualHandle(lOldIndividualHandle);
}
