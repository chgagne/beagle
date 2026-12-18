/*
 *  Artifical ant (ant)
 *  Copyright (C) 2006-2026 by Christian Gagne
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  https://christiangagne.net
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   ant/TurnRight.cpp
 *  \brief  Implementation of class TurnRight.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/EC.hpp"
#include "TurnRight.hpp"
#include "AntSimulator.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the terminal, named `R`, with no argument.
 */
TurnRight::TurnRight() :
	GP::Primitive(0, "R")
{ }


/*!
 *  \brief Turns the ant clockwise with AntSimulator::turnRight().
 *  \param outDatum Datum of the tree, which is the AntSimulator.
 *  \param ioContext Evolutionary context; not used.
 *
 *  Does nothing once the action budget is spent.
 */
void TurnRight::execute(GP::Datum& outDatum, GP::Context& /*ioContext*/)
{
	AntSimulator& lSimulator = castObjectT<AntSimulator&>(outDatum);
	if(lSimulator.getMovesDone() >= lSimulator.getMaxMoves()) return;
	lSimulator.turnRight();
}
