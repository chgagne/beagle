/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 */

/*!
 *  \file    beagle/GP/src/Exp.cpp
 *  \brief   Source code of class GP::Exp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 21:09:15 $
 */

#include <cmath>

#include "beagle/GP/Exp.hpp"
#include "beagle/Double.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif // Beagle_UseRTTI == 1

using namespace Beagle;


/*!
 *  \brief Construct a new exponential primitive.
 *  \param inName Name of the exponential primitive.
 */
GP::Exp::Exp(std::string inName) :
  Beagle::GP::Primitive(1, inName)
{ }


/*!
 *  \brief Return the Double tag needed as input for the primitive Exp.
 *  \param inN Index of the argument to get the tag.
 *  \return String tagging the data type Double.
 *  \throw AssertException If the index inN given is not 0.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string GP::Exp::getArgType(unsigned int inN) const
{
#if Beagle_UseRTTI == 1
  Beagle_AssertM(inN < 1);
  return std::string(typeid(Double).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getArgType","GP::Exp");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Return the string tagging the Double type returned but the primitive Exp.
 *  \return String tagging the Double type returned.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string Beagle::GP::Exp::getReturnType() const
{
#if Beagle_UseRTTI == 1
  return std::string(typeid(Double).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::Exp");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Execute the characteristic operation of a exponential of number.
 *  \param outDatum Result of the exponential.
 *  \param ioContext Evolutionary context.
 */
void GP::Exp::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
  Double& lResult = castObjectT<Double&>(outDatum);
  get1stArgument(lResult, ioContext);
  lResult = std::exp(lResult);
}

