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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/GA/src/CrossoverOp.cpp
 *  \brief  Source code of class GA::CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.33 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#include <algorithm>
#include <string>

#include "beagle/GA/CrossoverOp.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA crossover operator.
 *  \param inMatingPbName Mating probability parameter name.
 *  \param inName Name of the operator.
 */
GA::CrossoverOp::CrossoverOp(std::string inMatingPbName, std::string inName) :
  Beagle::CrossoverOp(inMatingPbName, inName)
{ }


/*!
 *  \brief Initialize the GA crossover operator.
 *  \param ioSystem System of the evolution.
 */
void GA::CrossoverOp::initialize(System& ioSystem)
{
  Beagle::CrossoverOp::initialize(ioSystem);
  
  if(ioSystem.getRegister().isRegistered(mMatingProbaName)) {
    ioSystem.getRegister().deleteEntry(mMatingProbaName);
  }
  
  if(ioSystem.getRegister().isRegistered(mMatingProbaName)) {
    mMatingProba = castHandleT<Float>(ioSystem.getRegister()[mMatingProbaName]);
  } else {
    mMatingProba = new Float(float(0.3));
    Register::Description lProbaDescription(
      "Individual crossover probability",
      "Float",
      "0.3",
      "Crossover probability of a single individual."
    );
    ioSystem.getRegister().addEntry(mMatingProbaName, mMatingProba, lProbaDescription);
  }
}


/*!
 *  \brief Mate two GA individuals for a crossover.
 *  \param ioIndiv1   First individual to mate.
 *  \param ioContext1 Evolutionary context of the first individual.
 *  \param ioIndiv2   Second individual to mate.
 *  \param ioContext2 Evolutionary context of the second individual.
 *  \return True if the individuals are effectively mated, false if not.
 */
bool GA::CrossoverOp::mate(Beagle::Individual& ioIndiv1, Context& ioContext1,
                           Beagle::Individual& ioIndiv2, Context& ioContext2)
{
  GA::Individual& lIndiv1 = castObjectT<GA::Individual&>(ioIndiv1);
  GA::Individual& lIndiv2 = castObjectT<GA::Individual&>(ioIndiv2);

  unsigned int lNbGenotypes = minOf<unsigned int>(lIndiv1.size(), lIndiv2.size());
  if(lNbGenotypes == 0) return false;
  if(lNbGenotypes == 1) {
    unsigned int lNbBits = minOf<unsigned int>(lIndiv1[0]->size(), lIndiv2[0]->size());
    if(lNbBits < 2) return false;
    unsigned int lMatingPoint = ioContext1.getSystem().getRandomizer().rollInteger(1, (lNbBits-1));

    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover", "Beagle::GA::CrossoverOp",
      std::string("The first bitstring mated is (before GA crossover): ")+
      lIndiv1[0]->serialize()
    );
    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover", "Beagle::GA::CrossoverOp",
      std::string("The second bitstring mated is (before GA crossover): ")+
      lIndiv2[0]->serialize()
    );
    Beagle_LogVerboseM(
      ioContext1.getSystem().getLogger(),
      "crossover", "Beagle::GA::CrossoverOp",
      std::string("Mating individuals before the ")+
      uint2ordinal(lMatingPoint+1)+std::string(" element")
    );
             
    for(unsigned int i=0; i<lMatingPoint; ++i) {
      bool lTemp = (*lIndiv1[0])[i];
      (*lIndiv1[0])[i] = (*lIndiv2[0])[i];
      (*lIndiv2[0])[i] = lTemp;
    }

    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover",  "Beagle::GA::CrossoverOp",
      std::string("The first bitstring mated is (after GA crossover): ")+
      lIndiv1[0]->serialize()
    );
    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover",  "Beagle::GA::CrossoverOp",
      std::string("The second bitstring mated is (after GA crossover): ")+
      lIndiv2[0]->serialize()
    );
  }
  else {
    unsigned int lNbTotalBits = 0;
    std::vector<unsigned int> lNbBits;
    for(unsigned int i=0; i<lNbGenotypes; i++) {
      unsigned int lNbBitsI = minOf<unsigned int>(lIndiv1[i]->size(), lIndiv2[i]->size());
      lNbBits.push_back(lNbBitsI);
      lNbTotalBits += lNbBitsI; 
    }
    if(lNbTotalBits < 2) return false;
    unsigned int lMatingPoint =
      ioContext1.getSystem().getRandomizer().rollInteger(0, (lNbTotalBits-1));
    unsigned int lMatingGenotype = 0;
    for(; (lMatingGenotype+1)<lNbGenotypes; lMatingGenotype++) {
      if(lMatingPoint < lNbBits[lMatingGenotype]) break;
      else lMatingPoint -= lNbBits[lMatingGenotype];
    }

    Beagle_LogVerboseM(
      ioContext1.getSystem().getLogger(),
      "crossover",  "Beagle::GA::CrossoverOp",
      std::string("Mating the ")+uint2ordinal(lMatingGenotype+1)+
      std::string(" bitstrings before the ")+uint2ordinal(lMatingPoint+1)+std::string(" element")
    );

    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover",  "Beagle::GA::CrossoverOp",
      std::string("The first bitstring mated is (before GA crossover): ")+
      lIndiv1[lMatingGenotype]->serialize()
    );
    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover",  "Beagle::GA::CrossoverOp",
      std::string("The second bitstring mated is (before GA crossover): ")+
      lIndiv2[lMatingGenotype]->serialize()
    );
    
    for(unsigned int i=0; i<lMatingPoint; ++i) {
      bool lTemp = (*lIndiv1[lMatingGenotype])[i];
      (*lIndiv1[lMatingGenotype])[i] = (*lIndiv2[lMatingGenotype])[i];
      (*lIndiv2[lMatingGenotype])[i] = lTemp;
    }

    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover",  "Beagle::GA::CrossoverOp",
      std::string("The first bitstring mated is (after GA crossover): ")+
      lIndiv1[lMatingGenotype]->serialize()
    );
    Beagle_LogDebugM(
      ioContext1.getSystem().getLogger(),
      "crossover",  "Beagle::GA::CrossoverOp",
      std::string("The second bitstring mated is (after GA crossover): ")+
      lIndiv2[lMatingGenotype]->serialize()
    );
  }
  
  return true;
}

