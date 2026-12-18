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
 *  \file   ant/Progn.cpp
 *  \brief  Implementation of class Progn.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/EC.hpp"
#include "Progn.hpp"
#include "AntSimulator.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a sequence primitive, named `P` followed by the number of arguments.
 *  \param inNbArguments Number of arguments (2 by default).
 */
Progn::Progn(unsigned int inNbArguments) :
	GP::Primitive(inNbArguments, std::string("P") + uint2str(inNbArguments))
{ }


/*!
 *  \brief Runs the arguments in order, stopping once the action budget is spent.
 *  \param outDatum Datum of the tree, which is the AntSimulator; it is passed to
 *    each argument.
 *  \param ioContext Evolutionary context, used to run the arguments.
 *
 *  The budget is checked before the first argument and after each one.
 */
void Progn::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
	AntSimulator& lSimulator = castObjectT<AntSimulator&>(outDatum);
	if(lSimulator.getMovesDone() >= lSimulator.getMaxMoves()) return;
	for(unsigned int i = 0; i < getNumberArguments(); ++i) {
		getArgument(i, lSimulator, ioContext);
		if(lSimulator.getMovesDone() >= lSimulator.getMaxMoves()) return;
	}
}
