/*
 *  SPAM e-mail database (spambase):
 *  Machine learning using strongly-typed GP with Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle-Examples/spambase/IfThenElse.cpp
 *  \brief  Implementation of the class IfThenElse.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"
#include "IfThenElse.hpp"

#include <cmath>
#include <fstream>

using namespace Beagle;


/*!
 *  \brief Constructs the primitive, with 3 arguments and the name `IF`.
 */
IfThenElse::IfThenElse() :
	Beagle::GP::Primitive(3, "IF")
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of an argument: Bool for the condition (0), Double for
 *    the branches (1 and 2).
 *  \param inN Index of the argument, 0 to 2.
 *  \param ioContext Evolutionary context (not used).
 *  \return The type_info of Beagle::Bool or Beagle::Double.
 *  \throw Beagle::AssertException If \p inN is greater than 2 (Debug builds only).
 */
const std::type_info* IfThenElse::getArgType(unsigned int inN, Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_AssertM(inN < 3);
	if(inN == 0) return &typeid(Bool);
	return &typeid(Double);
}


/*!
 *  \brief Returns the type of the result: Double.
 *  \param ioContext Evolutionary context (not used).
 *  \return The type_info of Beagle::Double.
 */
const std::type_info* IfThenElse::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	return &typeid(Double);
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Evaluates the condition, then the 2nd argument if it is true, the 3rd
 *    otherwise.
 *  \param outDatum Result, a Beagle::Double: the value of the branch evaluated.
 *  \param ioContext Evolutionary context, used to execute the child subtrees.
 */
void IfThenElse::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
	Bool lCondition;
	get1stArgument(lCondition, ioContext);
	if(lCondition == true)
		get2ndArgument(outDatum, ioContext);
	else
		get3rdArgument(outDatum, ioContext);
}
