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
 *  $Revision: 1.15 $
 *  $Date: 2002/11/15 04:03:51 $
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
  Beagle::CrossoverOp(inName)
{ }


/*!
 *  \brief Initialize the GA crossover operator.
 *  \param ioSystem System of the evolution.
 */
void GA::CrossoverOp::initialize(System& ioSystem)
{
  Beagle::CrossoverOp::initialize(ioSystem);
  if(ioSystem.getRegister().isRegistered("ec.cx.prob")) {
    ioSystem.getRegister().deleteEntry("ec.cx.prob");
  }
  
  if(ioSystem.getRegister().isRegistered("ga.cx.indpb")) {
    mMatingProba = castHandleT<Float>(ioSystem.getRegister()["ga.cx.indpb"]);
  } else {
    mMatingProba = new Float(float(0.3));
    Register::Description lProbaDescription(
      "Individual crossover probability",
      "Float",
      "0.3",
      "Crossover probability of a single individual."
    );
    ioSystem.getRegister().addEntry("ga.cx.indpb", mMatingProba, lProbaDescription);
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
  GA::Individual& lIndiv1 = castObjectT<GA::Individual&>(ioIndiv1);
  GA::Individual& lIndiv2 = castObjectT<GA::Individual&>(ioIndiv2);

  unsigned int lNbGenotypes = Beagle_MinM(lIndiv1.size(), lIndiv2.size());
  if(lNbGenotypes == 0) return;
  if(lNbGenotypes == 1) {
    unsigned int lNbBits = Beagle_MinM(lIndiv1[0]->size(), lIndiv2[0]->size());
    if(lNbBits < 2) return;
    unsigned int lMatingPoint = ioContext1.getSystem().getRandomizer().rollInteger(1, (lNbBits-1));
    std::swap_ranges(lIndiv1[0]->begin(),
                     lIndiv1[0]->begin()+lMatingPoint,
                     lIndiv2[0]->begin());
  }
  else {
    unsigned int lNbTotalBits = 0;
    std::vector<unsigned int> lNbBits;
    for(unsigned int i=0; i<lNbGenotypes; i++) {
      unsigned int lNbBitsI = Beagle_MinM(lIndiv1[i]->size(), lIndiv2[i]->size());
      lNbBits.push_back(lNbBitsI);
      lNbTotalBits += lNbBitsI; 
    }
    if(lNbTotalBits < 2) return;
    unsigned int lMatingPoint =
      ioContext1.getSystem().getRandomizer().rollInteger(0, (lNbTotalBits-1));
    unsigned int lMatingGenotype = 0;
    for(; (lMatingGenotype+1)<lNbGenotypes; lMatingGenotype++) {
      if(lMatingPoint < lNbBits[lMatingGenotype]) break;
      else lMatingPoint -= lNbBits[lMatingGenotype];
    }
    std::swap_ranges(lIndiv1[lMatingGenotype]->begin(),
                     lIndiv1[lMatingGenotype]->begin()+lMatingPoint,
                     lIndiv2[lMatingGenotype]->begin());
  }
}

