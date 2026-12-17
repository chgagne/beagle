/*
 *  Artifical ant (ant)
 *  Copyright (C) 2006-2026 by Christian Gagne
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   ant/TurnLeft.cpp
 *  \brief  Implementation of class TurnLeft.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/EC.hpp"
#include "TurnLeft.hpp"
#include "AntSimulator.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the terminal, named `L`, with no argument.
 */
TurnLeft::TurnLeft() :
	GP::Primitive(0, "L")
{ }


/*!
 *  \brief Turns the ant counter-clockwise with AntSimulator::turnLeft().
 *  \param outDatum Datum of the tree, which is the AntSimulator.
 *  \param ioContext Evolutionary context; not used.
 *
 *  Does nothing once the action budget is spent.
 */
void TurnLeft::execute(GP::Datum& outDatum, GP::Context& /*ioContext*/)
{
	AntSimulator& lSimulator = castObjectT<AntSimulator&>(outDatum);
	if(lSimulator.getMovesDone() >= lSimulator.getMaxMoves()) return;
	lSimulator.turnLeft();
}
