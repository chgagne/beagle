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
 *  \file    beagle/GP/src/Nand.cpp
 *  \brief   Source code of class GP::Nand.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 21:09:16 $
 */

#include "beagle/GP/Nand.hpp"
#include "beagle/Bool.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif // Beagle_UseRTTI == 1

using namespace Beagle;


/*!
 *  \brief Construct a new boolean NAND primitive.
 *  \param inName Name of the addition primitive.
 */
GP::Nand::Nand(std::string inName) :
  Beagle::GP::Primitive(2, inName)
{ }


/*!
 *  \brief Return the Bool tag needed as input for the primitive Nand.
 *  \param inN Index of the argument to get the tag.
 *  \return String tagging the data type Bool.
 *  \throw AssertException If the index inN given is > to 1.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string GP::Nand::getArgType(unsigned int inN) const
{
#if Beagle_UseRTTI == 1
  Beagle_AssertM(inN < 2);
  return std::string(typeid(Bool).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getArgType","GP::Nand");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Return the string tagging the Bool type returned but the primitive Nand.
 *  \return String tagging the Bool type returned.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string Beagle::GP::Nand::getReturnType() const
{
#if Beagle_UseRTTI == 1
  return std::string(typeid(Bool).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::Nand");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Execute the characteristic operation of logical NAND between two bools.
 *  \param outDatum Result of the logical NAND.
 *  \param ioContext Evolutionary context.
 */
void GP::Nand::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
  Bool& lResult = castObjectT<Bool&>(outDatum);
  Bool lArg2;
  get1stArgument(lResult, ioContext);
  get2ndArgument(lArg2, ioContext);
  lResult = !(lResult && lArg2);
}

