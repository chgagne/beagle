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
 *  \file    beagle/GP/src/MaxHitsTermOp.cpp
 *  \brief   Implementation of the class MaxHitsTermOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 21:09:16 $
 */

#include <cmath>

#include "beagle/GP/MaxHitsTermOp.hpp"
#include "beagle/GP/KozaFitness.hpp"
#include "beagle/System.hpp"
#include "beagle/Register.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new MaxHitsTermOp termination operator.
 *  \param inMaxHits Number of hits required to stop the evolution.
 *  \param inName Name of the evaluation operator.
 */
GP::MaxHitsTermOp::MaxHitsTermOp(unsigned int inMaxHits, std::string inName) :
  MaxGenerationTermOp(inName),
  mMaxHits(NULL),
  mMaxHitsDefault(inMaxHits)
{ }


/*!
 *  \brief Initialize the MaxHitsTermOp termination operator.
 *  \param ioSystem System used to initialize the operator.
 */
void GP::MaxHitsTermOp::initialize(Beagle::System& ioSystem)
{
  MaxGenerationTermOp::initialize(ioSystem);

  if(ioSystem.getRegister().isRegistered("evol.maxhits")) {
    mMaxHits = castHandleT<UInt>(ioSystem.getRegister()["evol.maxhits"]);
  }
  else {
    mMaxHits = new UInt(mMaxHitsDefault);
    Register::Description lDescription(
      "Max. hits stop criteria", "UInt", uint2str(mMaxHitsDefault),
      "Number of hits of an individual of any of deme's hall-of-fame to stop the evolution."
    );
    ioSystem.getRegister().addEntry("evol.maxhits", mMaxHits, lDescription);
  }
}


/*!
 *  \brief Check if the evolution must terminate.
 *  \param inDeme Actual deme of the evolution.
 *  \param inContext Actual evolution context.
 *  \return True if the ending criterion is reached, false if not.
 */
bool GP::MaxHitsTermOp::terminate(const Beagle::Deme& inDeme,
                                  const Beagle::Context& inContext)
{
  if(MaxGenerationTermOp::terminate(inDeme, inContext)) return true;
  for(unsigned int i=0; i<inDeme.getHallOfFame().size(); i++) {
    const GP::KozaFitness::Handle lFitness =
      castHandleT<const GP::KozaFitness>(inDeme.getHallOfFame()[i]->getFitness());
    if(*mMaxHits <= lFitness->getHits()) return true;
  }
  return false;
}

