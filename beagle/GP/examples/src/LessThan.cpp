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
 *  \file    LessThan.cpp
 *  \brief   Implementation of the class LessThan.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2002/06/12 16:47:46 $
 */

#include <cmath>
#include <fstream>
#include "LessThan.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new LessThan primitive.
 *  \param inName Name of the comparision primitive.
 */
LessThan::LessThan(std::string inName) :
  Beagle::GP::Primitive(2, inName)
{ }


/*!
 *  \brief Return the Double tag needed as input for the primitive LessThan.
 *  \param inN Index of the argument to get the tag.
 *  \return String tagging the data type Double.
 *  \throw AssertException If the index inN given is > to 1.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string LessThan::getArgType(unsigned int inN) const
{
#if Beagle_UseRTTI == 1
  Beagle_AssertM(inN < 2);
  return std::string(typeid(Double).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getArgType","LessThan");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Return the string tagging the Bool type returned but the primitive LessThan.
 *  \return String tagging the Bool type returned.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string LessThan::getReturnType() const
{
#if Beagle_UseRTTI == 1
  return std::string(typeid(Bool).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::LessThan");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Execute the comparison operation between two Double, returning a Bool.
 *  \param outDatum Result of the comparison.
 *  \param ioContext Evolutionary context.
 */
void LessThan::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
  Bool& lResult = castObjectT<Bool&>(outDatum);
  Double lArgs[2];
  getArguments(lArgs, sizeof(Double), ioContext);
  lResult = lArgs[0].getWrappedValue() < lArgs[1].getWrappedValue();
}




