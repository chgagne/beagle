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
 *  \file    TournamentSelectionOp.cpp
 *  \brief   Source code of class TournamentSelectionOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 19, 2002
 *
 *  $Id: TournamentSelectionOp.cpp,v 1.6 2002/03/18 19:54:53 cgagne Exp cgagne $
 */

#include "beagle/TournamentSelectionOp.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a tournament selection operator.
 *  \param inName Name of the tournament selection operator.
 */
TournamentSelectionOp::TournamentSelectionOp(std::string inName) :
  SelectionOp(inName),
  mNumberParticipants(new UInt(2))
{ }


/*!
 *  \brief Initialize the tournament selection operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void TournamentSelectionOp::initialize(System& ioSystem)
{
  Register::Description lDescription(
    std::string("Size of tournaments"),
    std::string("UInt"),
    std::string("2"),
    std::string("Number of participants to each selection tournaments.")
  );
  ioSystem.getRegister().addEntry(std::string("tournaments.size"),
                                  mNumberParticipants,
                                  lDescription);
}


/*!
 *  \brief Select an individual using the tournament selection method.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 *  \return Index of the choosen individual in the deme.
 */
unsigned int TournamentSelectionOp::selectIndividual(Deme& ioDeme, Context& ioContext)
{
  Beagle_ValidateParameterM(mNumberParticipants->getWrappedValue() > 0,
                            "tournaments,size", ">0");

  unsigned int lChoosenIndividual =
    ioContext.getSystem().getRandomizer().rollInteger(0,ioDeme.size()-1);
  for(unsigned int j=1; j<mNumberParticipants->getWrappedValue(); j++) {
    unsigned int lTriedIndividual =
      ioContext.getSystem().getRandomizer().rollInteger(0,ioDeme.size()-1);
    if(ioDeme[lChoosenIndividual]->isLess(*ioDeme[lTriedIndividual]))
      lChoosenIndividual = lTriedIndividual;
  }
  return lChoosenIndividual;
}
