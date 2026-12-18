/*
 *  SPAM e-mail database (spambase):
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle-Examples/spambase/EqualTo.cpp
 *  \brief  Implementation of the class EqualTo.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"
#include "EqualTo.hpp"

#include <cmath>
#include <fstream>

using namespace Beagle;


/*!
 *  \brief Constructs the primitive, with 2 arguments and the name `EQ`.
 */
EqualTo::EqualTo() :
	Beagle::GP::Primitive(2, "EQ")
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of an argument: Double for both.
 *  \param inN Index of the argument, 0 or 1.
 *  \param ioContext Evolutionary context (not used).
 *  \return The type_info of Beagle::Double.
 *  \throw Beagle::AssertException If \p inN is greater than 1 (Debug builds only).
 */
const std::type_info* EqualTo::getArgType([[maybe_unused]] unsigned int inN, Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_AssertM(inN < 2);
	return &typeid(Double);
}


/*!
 *  \brief Returns the type of the result: Bool.
 *  \param ioContext Evolutionary context (not used).
 *  \return The type_info of Beagle::Bool.
 */
const std::type_info* EqualTo::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	return &typeid(Bool);
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Evaluates both arguments and tests whether they are equal.
 *  \param outDatum Result, a Beagle::Bool: true if the two values are exactly equal.
 *  \param ioContext Evolutionary context, used to execute the child subtrees.
 */
void EqualTo::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
	Bool&  lResult = castObjectT<Bool&>(outDatum);
	Double lArgs[2];
	getArguments(lArgs, sizeof(Double), ioContext);
	lResult = lArgs[0].getWrappedValue() == lArgs[1].getWrappedValue();
}
