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
 *  \file   beagle/src/SelectTournamentOp.cpp
 *  \brief  Source code of class SelectTournamentOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.23 $
 *  $Date: 2003/05/28 14:15:37 $
 */

#include "beagle/SelectTournamentOp.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/System.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a tournament selection operator.
 *  \param inName Name of the tournament selection operator.
 */
SelectTournamentOp::SelectTournamentOp(std::string inName) :
  SelectionOp(inName),
  mNumberParticipants(NULL)
{ }


/*!
 *  \brief Initialize the tournament selection operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void SelectTournamentOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("ec.sel.tournsize")) {
    mNumberParticipants =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.sel.tournsize"));
  } else {
    mNumberParticipants = new UInt(2);
    Register::Description lDescription(
      "Selection tournaments size",
      "UInt",
      "2",
      "Number of participants for tournament selection."
    );
    ioSystem.getRegister().addEntry("ec.sel.tournsize", mNumberParticipants, lDescription);
  }
}


/*!
 *  \brief Select an individual using the tournament selection method.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 *  \return Index of the choosen individual in the deme.
 */
unsigned int SelectTournamentOp::selectIndividual(Deme& ioDeme, Context& ioContext)
{
  Beagle_ValidateParameterM(mNumberParticipants->getWrappedValue() > 0,
                            "ec.sel.tournsize", ">0");

  unsigned int lChoosenIndividual =
    ioContext.getSystem().getRandomizer().rollInteger(0,((unsigned int)ioDeme.size())-1);
  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "selection", "Beagle::SelectTournamentOp",
    std::string("Starting by choosing the ")+
    uint2ordinal(lChoosenIndividual+1)+" individual"
  );
  
  for(unsigned int j=1; j<mNumberParticipants->getWrappedValue(); j++) {
    unsigned int lTriedIndividual =
      ioContext.getSystem().getRandomizer().rollInteger(0,((unsigned int)ioDeme.size())-1);
    if(ioDeme[lChoosenIndividual]->isLess(*ioDeme[lTriedIndividual])) {
      lChoosenIndividual = lTriedIndividual;
      Beagle_LogDebugM(
        ioContext.getSystem().getLogger(),
        "selection", "Beagle::SelectTournamentOp",
        std::string("Trying the ")+uint2ordinal(lTriedIndividual+1)+
        " individual -> choosing it"
      );
    }
    else {
      Beagle_LogDebugM(
        ioContext.getSystem().getLogger(),
        "selection", "Beagle::SelectTournamentOp",
        std::string("Trying the ")+uint2ordinal(lTriedIndividual+1)+
        " individual -> the previously choosen one is better"
      );
    }
  }

  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "selection", "Beagle::SelectTournamentOp",
    std::string("Selecting the ")+uint2ordinal(lChoosenIndividual+1)+
    " individual"
  );  
  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "selection", "Beagle::SelectTournamentOp",
    std::string("Selected individual is: ")+
    ioDeme[lChoosenIndividual]->serialize()
  );
  
  return lChoosenIndividual;
}
