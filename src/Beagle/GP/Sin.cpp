/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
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
 *  \file   Beagle/GP/Sin.cpp
 *  \brief  Source code of class GP::Sin.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <cmath>

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

using namespace Beagle;


/*!
 *  \brief Constructs a sine primitive of one argument.
 *  \param inName Name of the primitive.
 */
GP::Sin::Sin(std::string inName) :
	Beagle::GP::Primitive(1, inName)
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of the argument (strongly typed GP).
 *  \param inN Index of the argument, 0 (checked in Debug builds only).
 *  \param ioContext Unused.
 *  \return The type_info of Beagle::Double.
 */
const std::type_info* GP::Sin::getArgType([[maybe_unused]] unsigned int inN, GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < 1);
	return &typeid(Double);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Unused.
 *  \return The type_info of Beagle::Double.
 */
const std::type_info* GP::Sin::getReturnType(GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(Double);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Computes the sine of the child, in radians.
 *  \param outResult Receives the sine; it must be a Beagle::Double.
 *  \param ioContext Context of the interpretation, set to this node.
 *
 *  Applies Beagle::GP::SinFunction, the function that Beagle::GP::SinT applies to
 *  each lane of a batch (since 4.1.0).
 */
void GP::Sin::execute(GP::Datum& outResult, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Double& lResult = castObjectT<Double&>(outResult);
	get1stArgument(lResult, ioContext);
	lResult = GP::SinFunction::apply(lResult.getWrappedValue());
	Beagle_StackTraceEndM();
}
