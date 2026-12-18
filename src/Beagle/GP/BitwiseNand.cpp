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
 *  \file   Beagle/GP/BitwiseNand.cpp
 *  \brief  Implementation of the class GP::BitwiseNand.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 */

#include "Beagle/GP.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

using namespace Beagle;


/*!
 *  \brief Constructs a bitwise NAND primitive of two arguments.
 *  \param inName Name of the primitive.
 */
GP::BitwiseNand::BitwiseNand(std::string inName) :
	Beagle::GP::Primitive(2, inName)
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of an argument (strongly typed GP).
 *  \param inN Index of the argument, 0 or 1 (checked in Debug builds only).
 *  \param ioContext Unused.
 *  \return The type_info of Beagle::Int.
 */
const std::type_info* GP::BitwiseNand::getArgType([[maybe_unused]] unsigned int inN, GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < 2);
	return &typeid(Int);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Unused.
 *  \return The type_info of Beagle::Int.
 */
const std::type_info* GP::BitwiseNand::getReturnType(GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(Int);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Computes `~(a & b)` on the values of the two children.
 *  \param outResult Receives the result; it must be a Beagle::Int.
 *  \param ioContext Context of the interpretation, set to this node.
 */
void GP::BitwiseNand::execute(GP::Datum& outResult, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Int& lResult = castObjectT<Int&>(outResult);
	Int  lArg2;
	get1stArgument(lResult, ioContext);
	get2ndArgument(lArg2, ioContext);
	lResult = ~(lResult.getWrappedValue() & lArg2.getWrappedValue());
	Beagle_StackTraceEndM();
}
