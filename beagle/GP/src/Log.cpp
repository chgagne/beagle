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
 *  \file    beagle/GP/src/Log.cpp
 *  \brief   Source code of class GP::Log.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 21:09:16 $
 */

#include <cmath>

#include "beagle/GP/Log.hpp"
#include "beagle/Double.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif // Beagle_UseRTTI == 1

using namespace Beagle;


/*!
 *  \brief Construct a new neperian logarithm primitive.
 *  \param inName Name of the neperian logarithm primitive.
 */
GP::Log::Log(std::string inName) :
  Beagle::GP::Primitive(1, inName)
{ }


/*!
 *  \brief Return the Double tag needed as input for the primitive Log.
 *  \param inN Index of the argument to get the tag.
 *  \return String tagging the data type Double.
 *  \throw AssertException If the index inN given is not 0.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string GP::Log::getArgType(unsigned int inN) const
{
#if Beagle_UseRTTI == 1
  Beagle_AssertM(inN < 1);
  return std::string(typeid(Double).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getArgType","GP::Log");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Return the string tagging the Double type returned but the primitive Log.
 *  \return String tagging the Double type returned.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string Beagle::GP::Log::getReturnType() const
{
#if Beagle_UseRTTI == 1
  return std::string(typeid(Double).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::Log");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  The Log primitive give as result 1. when the input is 0.0.
 *  The logarithm is calculated on the absolute value of the input.
 *  \brief Execute the characteristic operation of a protected neperian logarithm of Double.
 *  \param outDatum Result of the neperian logarithm.
 *  \param ioContext Evolutionary context.
 */
void GP::Log::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
  Double& lResult = castObjectT<Double&>(outDatum);
  get1stArgument(lResult, ioContext);
  if(lResult == 0.) lResult = 1.;
  else lResult = std::log(std::fabs(lResult));
}

