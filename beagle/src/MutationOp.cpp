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
 *  \file   beagle/src/MutationOp.cpp
 *  \brief  Source code of class MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.24 $
 *  $Date: 2003/05/28 14:15:37 $
 */

#include "beagle/MutationOp.hpp"
#include "beagle/Deme.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a plain new mutation operator.
 *  \param inName Name of the mutation operator.
 */
MutationOp::MutationOp(std::string inName) :
  Operator(inName),
  mMutationProba(NULL)
{ }


/*!
 *  \brief Initialize the mutation operator.
 *  \param ioSystem Reference to the system to use for the initialization.
 */
void MutationOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ec.mut.prob")) {
    mMutationProba =
      castHandleT<Float>(ioSystem.getRegister().getEntry("ec.mut.prob"));
  } else {
    mMutationProba = new Float((float)0.1);
    Register::Description lDescription(
      "Individual mutation probability",
      "Float",
      "0.1",
      "Mutation probability for a single individual."
    );
    ioSystem.getRegister().addEntry("ec.mut.prob", mMutationProba, lDescription);
  }
}


/*!
 *  \brief Apply the mutation operation on the deme.
 *  \param ioDeme Current deme of individuals to mutate.
 *  \param ioContext Context of the evolution.
 */
void MutationOp::operate(Deme& ioDeme, Context& ioContext)
{
  Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
  unsigned int lOldIndividualIndex = ioContext.getIndividualIndex();
  Beagle_LogTraceM(
    ioContext.getSystem().getLogger(),
    "mutation", "Beagle::MutationOp",
    std::string("Mutating individuals of the ")+
    uint2ordinal(ioContext.getDemeIndex()+1)+" deme"
  );
  Beagle_LogVerboseM(
    ioContext.getSystem().getLogger(),
    "mutation", "Beagle::MutationOp",
    std::string("Mutating individuals with probability ")+
    dbl2str(mMutationProba->getWrappedValue())
  );

  for(unsigned int i=0; i<ioDeme.size(); i++) {
    if(ioContext.getSystem().getRandomizer().rollUniform() <= mMutationProba->getWrappedValue()) {
      ioContext.setIndividualIndex(i);
      ioContext.setIndividualHandle(ioDeme[i]);
      Beagle_LogVerboseM(
        ioContext.getSystem().getLogger(),
        "mutation", "Beagle::MutationOp",
        std::string("Mutating the ")+uint2ordinal(i+1)+" individual"
      );
      bool lMutated = mutate(*ioDeme[i], ioContext);
      if(lMutated && (ioDeme[i]->getFitness() != NULL))
        ioDeme[i]->getFitness()->setInvalid();
    }
  }
  ioContext.setIndividualIndex(lOldIndividualIndex);
  ioContext.setIndividualHandle(lOldIndividualHandle);
}
