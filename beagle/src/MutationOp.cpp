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
 *  \file    MutationOp.cpp
 *  \brief   Source code of class MutationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 20, 2002
 *
 *  $Id: MutationOp.cpp,v 1.6 2002/03/18 19:54:53 cgagne Exp cgagne $
 */

#include "beagle/MutationOp.hpp"
#include "beagle/Deme.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a plain new mutation operator.
 *  \param inName Name of the mutation operator.
 */
MutationOp::MutationOp(std::string inName) :
  Operator(inName),
  mMutationProba(new Float(0.1))
{ }


/*!
 *  \brief Initialize the mutation operator.
 *  \param ioSystem Reference to the system to use for the initialization.
 */
void MutationOp::initialize(System& ioSystem)
{
  Register::Description lDescription(
    std::string("Individual mutation probability"),
    std::string("Float"),
    std::string("0.1"),
    std::string("Single individual mutation probability for a generation.")
  );
  ioSystem.getRegister().addEntry(std::string("mutation.proba"), mMutationProba, lDescription);
}


/*!
 *  \brief Apply the mutation operation on the deme.
 *  \param ioDeme Current deme of individuals to mutate.
 *  \param ioContext Context of the evolution.
 */
void MutationOp::operate(Deme& ioDeme, Context& ioContext)
{
  Beagle_ValidateParameterM(mMutationProba->getWrappedValue() >= 0.0,
                            "mutation.proba", "<0");

  for(unsigned int i=0; i<ioDeme.size(); i++) {
    if(ioContext.getSystem().getRandomizer().rollUniform() <= mMutationProba->getWrappedValue()) {
      ioContext.setIndividualIndex(i);
      ioContext.setIndividualHandle(ioDeme[i]);
      mutate(*ioDeme[i], ioContext);
      if(ioDeme[i]->getFitness() != NULL) ioDeme[i]->getFitness()->setInvalid();
    }
  }
}
