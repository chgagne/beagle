/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    CrossoverOp.cpp
 *  \brief   Source code of class CrossoverOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 20, 2002
 *
 *  $Id: CrossoverOp.cpp,v 1.6 2002/03/18 19:54:53 cgagne Exp cgagne $
 */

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
  mMatingProba(new Float(0.5))
{ }


/*!
 *  \brief Initialize the crossover operator.
 *  \param ioSystem Reference to the system to use for the initialization.
 */
void CrossoverOp::initialize(System& ioSystem)
{
  Register::Description lDescription(
    std::string("Individual crossover probability"),
    std::string("Float"),
    std::string("0.5"),
    std::string("Single individual crossover probability for a generation.")
  );
  ioSystem.getRegister().addEntry(std::string("crossover.proba"), mMatingProba, lDescription);
}


/*!
 *  \brief Apply the crossover operation on the deme.
 *  \param ioDeme Current deme of individuals to mate.
 *  \param ioContext Context of the evolution.
 */
void CrossoverOp::operate(Deme& ioDeme, Context& ioContext)
{
  Beagle_ValidateParameterM(mMatingProba->getWrappedValue()>=0.0, "crossover.proba", "<0");

  unsigned int lNumberMating = (unsigned int)(0.5 * mMatingProba->getWrappedValue() * ioDeme.size());
  Context::Handle lContext2 =
    object_cast<Context*>(ioContext.getSystem().getContextAllocator().clone(ioContext));
  for(unsigned int i=0; i<lNumberMating; i++) {
    unsigned int lFirstMate  =
      ioContext.getSystem().getRandomizer().rollInteger(0,ioDeme.size()-1);
    unsigned int lSecondMate =
      ioContext.getSystem().getRandomizer().rollInteger(0,ioDeme.size()-2);
    if(lSecondMate >= lFirstMate) lSecondMate++;
    ioContext.setIndividualIndex(lFirstMate);
    ioContext.setIndividualHandle(ioDeme[lFirstMate]);
    lContext2->setIndividualIndex(lSecondMate);
    lContext2->setIndividualHandle(ioDeme[lSecondMate]);
    mate(*ioDeme[lFirstMate], ioContext, *ioDeme[lSecondMate], *lContext2);
    if(ioDeme[lFirstMate]->getFitness() != NULL) ioDeme[lFirstMate]->getFitness()->setInvalid();
    if(ioDeme[lSecondMate]->getFitness() != NULL) ioDeme[lSecondMate]->getFitness()->setInvalid();
  }
}
