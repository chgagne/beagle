/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/GP/src/Log.cpp
 *  \brief  Source code of class GP::Log.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:47 $
 */

#include <cmath>

#include "beagle/GP/Log.hpp"
#include "beagle/Double.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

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
#ifdef BEAGLE_HAVE_RTTI
  Beagle_AssertM(inN < 1);
  return typeid(Double).name();
#else  // BEAGLE_HAVE_RTTI
  throw Beagle_UndefinedMethodInternalExceptionM("getArgType","GP::Log");
  return "";
#endif // BEAGLE_HAVE_RTTI
}


/*!
 *  \brief Return the string tagging the Double type returned but the primitive Log.
 *  \return String tagging the Double type returned.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
std::string Beagle::GP::Log::getReturnType() const
{
#ifdef BEAGLE_HAVE_RTTI
  return typeid(Double).name();
#else  // BEAGLE_HAVE_RTTI
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::Log");
  return "";
#endif // BEAGLE_HAVE_RTTI
}


/*!
 *  \brief Execute the characteristic operation of a protected neperian logarithm of Double.
 *  \param outResult Result of the neperian logarithm.
 *  \param ioContext Evolutionary context.
 *  \par Note:
 *    The Log primitive give as result 1. when the input is 0.0.
 *    The logarithm is calculated on the absolute value of the input.
 */
void GP::Log::execute(GP::Datum& outResult, GP::Context& ioContext)
{
  Double& lResult = castObjectT<Double&>(outResult);
  get1stArgument(lResult, ioContext);
  if(fabs(lResult) > 0.000001) lResult = log(fabs(lResult));
  else lResult = 1.;
}

