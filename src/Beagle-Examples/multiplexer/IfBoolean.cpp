/*
 *  Boolean 11-multiplexer (multiplexer)
 *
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
