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
 *  \file   beagle/GA/src/MutationOp.cpp
 *  \brief  Source code of class GA::MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2002/07/04 19:24:23 $
 */

#include <algorithm>
#include <string>

#include "beagle/GA/MutationOp.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/GA/Individual.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA mutation operator.
 *  \param inName Name of the operator.
 */
GA::MutationOp::MutationOp(std::string inName) :
  Beagle::MutationOp(inName),
  mGeneMutateProba(NULL),
  mBitMutateProba(NULL)
{ }


/*!
 *  \brief Initialize the GA mutation operator.
 *  \param ioSystem System of the evolution.
 */
void GA::MutationOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ga.mutation.proba")) {
    mMutationProba = castHandleT<Float>(ioSystem.getRegister()["ga.mutation.proba"]);
  } else {
    mMutationProba = new Float(0.1);
    Register::Description lProbaDescription(
      "Individual mutation probability",
      "Float",
      "0.1",
      "Single individual mutation probability for a generation."
    );
    ioSystem.getRegister().addEntry("ga.mutation.proba", mMutationProba, lProbaDescription);
  }

  if(ioSystem.getRegister().isRegistered("ga.mutation.bitstringproba")) {
    mGeneMutateProba = castHandleT<Float>(ioSystem.getRegister()["ga.mutation.bitstringproba"]);
  } else {
    mGeneMutateProba = new Float(1.0);
    Register::Description lGeneDescription(
      "Bit string mutation probability",
      "Float",
      "1.0",
      "Mutation probability of a bit string during an individual mutation."
    );
    ioSystem.getRegister().addEntry("ga.mutation.bitstringproba",mGeneMutateProba,lGeneDescription);
  }

  if(ioSystem.getRegister().isRegistered("ga.mutation.bitproba")) {
    mBitMutateProba = castHandleT<Float>(ioSystem.getRegister()["ga.mutation.bitproba"]);
  } else {
    mBitMutateProba = new Float(0.1);
    Register::Description lBitDescription(
      "Bit mutation probability",
      "Float",
      "0.1",
      "Single bit negation probability when mutated."
    );
    ioSystem.getRegister().addEntry("ga.mutation.bitproba", mBitMutateProba, lBitDescription);
  }
}


/*!
 *  \brief Mutate a GA individual.
 *  \param ioIndividual GA individual to mutate.
 *  \param ioContext Context of the evolution.
 */
void GA::MutationOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
  GA::Individual& lIndividual = castObjectT<GA::Individual&>(ioIndividual);
  Beagle_ValidateParameterM(mGeneMutateProba->getWrappedValue()>=0.0,
    "ga.mutation.bitstringproba","<0");
  Beagle_ValidateParameterM(mBitMutateProba->getWrappedValue()>=0.0,"ga.mutation.bitproba","<0");
  for(unsigned int i=0; i<lIndividual.size(); i++) {
    if(ioContext.getSystem().getRandomizer().rollUniform() <=
       mGeneMutateProba->getWrappedValue()) {
      GA::BitString::Handle lBS = lIndividual[i];
      for(unsigned int j=0; j<lBS->size(); j++) {
        if(ioContext.getSystem().getRandomizer().rollUniform() <=
           mBitMutateProba->getWrappedValue()) {
          (*lBS)[j] = !(*lBS)[j];
        }
      }
    }
  }

}

