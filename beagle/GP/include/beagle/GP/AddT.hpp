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
 *  \file    beagle/GP/AddT.hpp
 *  \brief   Definition of the templated class GP::AddT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/06/13 04:06:59 $
 */

#ifndef Beagle_GP_AddT_hpp
#define Beagle_GP_AddT_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveInline.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/Datum.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif // Beagle_UseRTTI == 1


namespace Beagle {
namespace GP {

/*!
 *  \brief GP generic 2 arguments addition primitive class.
 *  \param T Type of the data added. operator+ must be properly defined for this type.
 */
template <class T>
class AddT : public Primitive {

public:

  // Standard Beagle Object member types
  //! GP::AddT allocator type.
  typedef AllocatorT<AddT<T>,Primitive::Alloc>
          Alloc;
  //! GP::AddT handle type.
  typedef PointerT<AddT<T>,Primitive::Handle>
          Handle;
  //! GP::AddT bag type.
  typedef ContainerT<AddT<T>,Primitive::Bag>
          Bag;

  explicit AddT(std::string inName=std::string("+"));
  virtual ~AddT() { }

  virtual std::string getArgType(unsigned int inN) const;
  virtual std::string getReturnType() const;
  virtual void        execute(GP::Datum& outDatum, GP::Context& ioContext);

};


//! Add primitive for the double type.
typedef AddT<Double>
        Add;

}
}


/*!
 *  \brief Construct a new addition primitive.
 *  \param inName Name of the addition primitive.
 */
template <class T>
Beagle::GP::AddT<T>::AddT(std::string inName) :
  Beagle::GP::Primitive(2, inName)
{ }


/*!
 *  \brief Return the tag of the type of data needed as input for the primitive AddT.
 *  \param inN Index of the argument to get the type tag.
 *  \return String tagging the data type needed.
 *  \throw AssertException If the index inN given is > to 1.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
template <class T>
std::string Beagle::GP::AddT<T>::getArgType(unsigned int inN) const
{
#if Beagle_UseRTTI == 1
  Beagle_AssertM(inN < 2);
  return std::string(typeid(T).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getArgType","GP::AddT");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Return the string tagging the type of data returned but the primitive AddT.
 *  \return String tagging the type of data returned.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
template <class T>
std::string Beagle::GP::AddT<T>::getReturnType() const
{
#if Beagle_UseRTTI == 1
  return std::string(typeid(T).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::AddT");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  operator+ must be properly defined for the type T, the type of data added.
 *  \brief Execute the characteristic operation of the addition primitive.
 *  \param outDatum Result of the addition.
 *  \param ioContext Evolutionary context.
 */
template <class T>
void Beagle::GP::AddT<T>::execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext)
{
  T& lResult = castObjectT<T&>(outDatum);
  T lArg2;
  get1stArgument(lResult, ioContext);
  get2ndArgument(lArg2, ioContext);
  lResult = lResult + lArg2;
}


#endif // Beagle_GP_AddT_hpp
