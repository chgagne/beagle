/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/GA/src/CrossoverOp.cpp
 *  \brief   Source code of class GA::CrossoverOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/06/12 21:09:14 $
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
  if(ioSystem.getRegister().isRegistered(std::string("ga.crossover.proba"))) {
    mMatingProba =
      castHandleT<Float>(ioSystem.getRegister().getEntry(std::string("ga.crossover.proba")));
  } else {
    mMatingProba = new Float(0.5);
    Register::Description lProbaDescription(
      std::string("Individual crossover probability"),
      std::string("Float"),
      std::string("0.5"),
      std::string("Single individual crossover probability at each generation.")
    );
    ioSystem.getRegister().addEntry(std::string("ga.crossover.proba"),
                                    mMatingProba, lProbaDescription);
  }

  if(ioSystem.getRegister().isRegistered(std::string("ga.crossover.bitstringproba"))) {
    mGeneMatingProba = castHandleT<Float>(
      ioSystem.getRegister().getEntry(std::string("ga.crossover.bitstringproba")));
  } else {
    mGeneMatingProba = new Float(1.0);
    Register::Description lGeneDescription(
      std::string("Bit string crossover probability"),
      std::string("Float"),
      std::string("1.0"),
      std::string("Mating probability of a bit string during an individual crossover.")
    );
    ioSystem.getRegister().addEntry(std::string("ga.crossover.bitstringproba"),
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

  const unsigned int lNbGenotypes = Beagle_MinM(ioIndiv1.size(), ioIndiv2.size());
  for(unsigned int i=0; i<lNbGenotypes; i++) {
    if((lGeneMatingProba >= 1.0) ||
       (ioContext1.getSystem().getRandomizer().rollUniform() <= lGeneMatingProba)) {
      GA::BitString::Handle lBS1 = castHandleT<GA::BitString>(ioIndiv1[i]);
      GA::BitString::Handle lBS2 = castHandleT<GA::BitString>(ioIndiv2[i]);
      const unsigned int lNbBits = Beagle_MinM(lBS1->size(), lBS2->size());

      Beagle_AssertM(lNbBits > 1);
      unsigned int lMatingPoint =
        ioContext1.getSystem().getRandomizer().rollInteger(1, lNbBits-1);
      std::swap_ranges(lBS1->begin(), lBS1->begin()+lMatingPoint, lBS2->begin());
    }
  }
}
