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
 *  \file   beagle/GA/src/CrossoverOp.cpp
 *  \brief  Source code of class GA::CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2002/07/04 19:24:22 $
 */

#include <algorithm>
#include <string>

#include "beagle/GA/CrossoverOp.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA crossover operator.
 *  \param inName Name of the operator.
 */
GA::CrossoverOp::CrossoverOp(std::string inName) :
  Beagle::CrossoverOp(inName),
  mGeneMatingProba(NULL)
{ }


/*!
 *  \brief Initialize the GA crossover operator.
 *  \param ioSystem System of the evolution.
 */
void GA::CrossoverOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ga.crossover.proba")) {
    mMatingProba = castHandleT<Float>(ioSystem.getRegister()["ga.crossover.proba"]);
  } else {
    mMatingProba = new Float(0.5);
    Register::Description lProbaDescription(
      "Individual crossover probability",
      "Float",
      "0.5",
      "Single individual crossover probability at each generation."
    );
    ioSystem.getRegister().addEntry("ga.crossover.proba", mMatingProba, lProbaDescription);
  }

  if(ioSystem.getRegister().isRegistered("ga.crossover.bitstringproba")) {
    mGeneMatingProba = castHandleT<Float>(ioSystem.getRegister()["ga.crossover.bitstringproba"]);
  } else {
    mGeneMatingProba = new Float(1.0);
    Register::Description lGeneDescription(
      "Bit string crossover probability",
      "Float",
      "1.0",
      "Mating probability of a bit string during an individual crossover."
    );
    ioSystem.getRegister().addEntry("ga.crossover.bitstringproba",
                                    mGeneMatingProba, lGeneDescription);
  }
}


/*!
 *  \brief Mate two GA individuals for a crossover.
 *  \param ioIndiv1   First individual to mate.
 *  \param ioContext1 Evolutionary context of the first individual.
 *  \param ioIndiv2   Second individual to mate.
 *  \param ioContext2 Evolutionary context of the second individual.
 */
void GA::CrossoverOp::mate(Beagle::Individual& ioIndiv1, Context& ioContext1,
                           Beagle::Individual& ioIndiv2, Context& ioContext2)
{
  const float lGeneMatingProba = mGeneMatingProba->getWrappedValue();
  Beagle_ValidateParameterM(lGeneMatingProba >= 0.0,"ga.crossover.bitstringproba","<0");
  GA::Individual& lIndiv1 = castObjectT<GA::Individual&>(ioIndiv1);
  GA::Individual& lIndiv2 = castObjectT<GA::Individual&>(ioIndiv2);

  const unsigned int lNbGenotypes = Beagle_MinM(lIndiv1.size(), lIndiv2.size());
  for(unsigned int i=0; i<lNbGenotypes; i++) {
    if((lGeneMatingProba >= 1.0) ||
       (ioContext1.getSystem().getRandomizer().rollUniform() <= lGeneMatingProba)) {
      const unsigned int lNbBits = Beagle_MinM(lIndiv1[i]->size(), lIndiv2[i]->size());
      Beagle_AssertM(lNbBits > 1);
      unsigned int lMatingPoint = ioContext1.getSystem().getRandomizer().rollInteger(1, lNbBits-1);
      std::swap_ranges(lIndiv1[i]->begin(),
                       lIndiv1[i]->begin()+lMatingPoint,
                       lIndiv2[i]->begin());
    }
  }
}
