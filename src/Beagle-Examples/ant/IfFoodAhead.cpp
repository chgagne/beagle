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
 *  \file   ant/IfFoodAhead.cpp
 *  \brief  Implementation of class IfFoodAhead.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/EC.hpp"
#include "IfFoodAhead.hpp"
#include "AntSimulator.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the primitive, named `IFA`, with 2 arguments.
 */
IfFoodAhead::IfFoodAhead() :
	GP::Primitive(2, "IFA")
{ }


/*!
 *  \brief Runs the first argument if the cell ahead holds food, the second otherwise.
 *  \param outDatum Datum of the tree, which is the AntSimulator; it is passed on
 *    to the argument run.
 *  \param ioContext Evolutionary context, used to run the argument.
 *
 *  Returns without sensing or running anything once the action budget is spent.
 */
void IfFoodAhead::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
	const AntSimulator& lSimulator = castObjectT<AntSimulator&>(outDatum);
	if(lSimulator.getMovesDone() >= lSimulator.getMaxMoves()) return;
	if(lSimulator.senseFood())
		get1stArgument(outDatum, ioContext);
	else
		get2ndArgument(outDatum, ioContext);
}
