/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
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
 *  \file   Beagle/GP/Cos.cpp
 *  \brief  Implementation of the class GP::Cos.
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
 *  \brief Constructs a cosine primitive of one argument.
 *  \param inName Name of the primitive.
 */
GP::Cos::Cos(std::string inName) :
	Beagle::GP::Primitive(1, inName)
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of the argument (strongly typed GP).
 *  \param inN Index of the argument, 0 (checked in Debug builds only).
 *  \return The type_info of Beagle::Double.
 */
const std::type_info* Beagle::GP::Cos::getArgType([[maybe_unused]] unsigned int inN, GP::Context&) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < 1);
	return &typeid(Double);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \return The type_info of Beagle::Double.
 */
const std::type_info* Beagle::GP::Cos::getReturnType(GP::Context&) const
{
	Beagle_StackTraceBeginM();
	return &typeid(Double);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Computes the cosine of the child, in radians.
 *  \param outResult Receives the cosine; it must be a Beagle::Double.
 *  \param ioContext Context of the interpretation, set to this node.
 */
void GP::Cos::execute(GP::Datum& outResult, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Double& lResult = castObjectT<Double&>(outResult);
	get1stArgument(lResult, ioContext);
	lResult = cos(lResult);
	Beagle_StackTraceEndM();
}
