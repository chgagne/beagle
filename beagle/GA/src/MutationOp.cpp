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
 *  \file    GA/src/CrossoverOp.cpp
 *  \brief   Source code of class GA::CrossoverOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 20, 2002
 *
 *  $Id: MutationOp.cpp,v 1.6 2002/03/20 21:00:08 cgagne Exp cgagne $
 */

#include <algorithm>
#include <string>

#include "beagle/GA/MutationOp.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA mutation operator.
 *  \param inName Name of the operator.
 */
GA::MutationOp::MutationOp(std::string inName) :
  Beagle::MutationOp(inName),
  mGeneMutateProba(new Float(1.0)),
  mBitMutateProba(new Float(0.1))
{ }


/*!
 *  \brief Initialize the GA mutation operator.
 *  \param ioSystem System of the evolution.
 */
void GA::MutationOp::initialize(System& ioSystem)
{
  Register::Description lProbaDescription(
    std::string("Individual mutation probability"),
    std::string("Float"),
    std::string("0.1"),
    std::string("Single individual mutation probability for a generation.")
  );
  ioSystem.getRegister().addEntry(std::string("ga.mutation.proba"),
                                  mMutationProba,
                                  lProbaDescription);

  Register::Description lGeneDescription(
    std::string("Bit string mutation probability"),
    std::string("Float"),
    std::string("1.0"),
    std::string("Mutation probability of a bit string during an individual mutation.")
  );
  ioSystem.getRegister().addEntry(std::string("ga.mutation.bitstringproba"),
                                  mGeneMutateProba,
                                  lGeneDescription);

  Register::Description lBitDescription(
    std::string("Bit mutation probability"),
    std::string("Float"),
    std::string("0.1"),
    std::string("Single bit negation probability when mutated.")
  );
  ioSystem.getRegister().addEntry(std::string("ga.mutation.bitproba"),
                                  mBitMutateProba,
                                  lBitDescription);
}


/*!
 *  \brief Mutate a GA individual.
 *  \param ioIndividual GA individual to mutate.
 *  \param ioContext Context of the evolution.
 */
void GA::MutationOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
  Beagle_ValidateParameterM(mGeneMutateProba->getWrappedValue() >= 0.0,
    "ga.mutation.bitstringproba", "<0");
  Beagle_ValidateParameterM(mBitMutateProba->getWrappedValue() >= 0.0,
    "ga.mutation.bitproba", "<0");
  for(unsigned int i=0; i<ioIndividual.size(); i++) {
    if(ioContext.getSystem().getRandomizer().rollUniform() <=
       mGeneMutateProba->getWrappedValue()) {
      GA::BitString::Handle lBS = object_cast<GA::BitString>(ioIndividual[i]);
      for(unsigned int j=0; j<lBS->size(); j++) {
        if(ioContext.getSystem().getRandomizer().rollUniform() <=
           mBitMutateProba->getWrappedValue()) {
          (*lBS)[j] = !(*lBS)[j];
        }
      }
    }
  }

}

