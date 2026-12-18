/*
 *  Boolean 11-multiplexer (multiplexer)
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
 *  \file   Beagle-Examples/multiplexer/IfBoolean.cpp
 *  \brief  Implementation of the class IfBoolean.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/GP.hpp"
#include "IfBoolean.hpp"

#include <cmath>
#include <fstream>

using namespace Beagle;


/*!
 *  \brief Constructs the primitive, with 3 arguments and the name `IF`.
 */
IfBoolean::IfBoolean() :
	Beagle::GP::Primitive(3, "IF")
{ }


/*!
 *  \brief Executes the condition, then the 2nd argument if it is true, the 3rd
 *    otherwise.
 *  \param outDatum Result, a Beagle::Bool: the value of the branch executed.
 *  \param ioContext Evolutionary context, used to execute the child subtrees.
 */
void IfBoolean::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
	Bool lCondition;
	get1stArgument(lCondition, ioContext);
	if(lCondition == true)
		get2ndArgument(outDatum, ioContext);
	else
		get3rdArgument(outDatum, ioContext);
}
