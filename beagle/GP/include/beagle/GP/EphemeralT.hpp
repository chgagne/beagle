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
 *  \file    beagle/GP/EphemeralT.hpp
 *  \brief   Definition of the templated class GP::EphemeralT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/13 04:06:59 $
 */

#ifndef Beagle_GP_EphemeralT_hpp
#define Beagle_GP_EphemeralT_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/PipedInputStream.hpp"
#include "beagle/PipedOutputStream.hpp"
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
 *  \brief Generic Randomly generated ephemeral constant primitive.
 *  \param T Type of the constants.
 */
template <class T>
class EphemeralT : public Primitive {

public:

  // Standard Beagle Object member types
  //! GP::EphemeralT allocator type.
  typedef AllocatorT<EphemeralT<T>,Primitive::Alloc>
          Alloc;
  //! GP::EphemeralT handle type.
  typedef PointerT<EphemeralT<T>,Primitive::Handle>
          Handle;
  //! GP::EphemeralT bag type.
  typedef ContainerT<EphemeralT<T>,Primitive::Bag>
          Bag;

  explicit EphemeralT(typename T::Handle inValue=NULL, std::string inName="Eph");
  virtual ~EphemeralT() { }

  /*!
   *  \brief  Generate a new ephemeral constant.
   *  \param  inName Name of the constant.
   *  \param  ioContext Context to use to generate the value.
   *  \return Handle to the ephemeral constant generated.
   */
  virtual GP::Primitive::Handle generate(std::string inName, GP::Context& ioContext) =0;

  virtual std::string           getAttribute() const;
  virtual std::string           getReturnType() const;
  virtual void                  getValue(Object& outValue);
  virtual GP::Primitive::Handle giveReference(GP::Context& ioContext);
  virtual void                  execute(GP::Datum& outDatum, GP::Context& ioContext);
  virtual void                  setAttribute(std::string inAttribute);
  virtual void                  setValue(const Object& inValue);

protected:
  typename T::Handle mValue;     //!< Value of the ephemeral.

};

}
}


/*!
 *  \brief Construct a new ephemeral constant. If the value is NULL, act a an ephemeral generator.
 *  \param inValue Value of the ephemeral constant. When NULL, act a an ephemeral generator.
 *  \param inName Name of the ephemeral primitive.
 */
template <class T>
Beagle::GP::EphemeralT<T>::EphemeralT(typename T::Handle inValue, std::string inName) :
  Beagle::GP::Primitive(0, inName),
  mValue(inValue)
{ }


/*!
 *  \brief Get the attribute, in this case the ephemeral constant value.
 *  \return Serialized ephemeral constant value, empty string if there is no value.
 */
template <class T>
std::string Beagle::GP::EphemeralT<T>::getAttribute() const
{
  if(mValue == NULL) return std::string("");
  std::ostringstream lStringOS;
  PipedOutputStream lPipedOS(lStringOS);
  mValue->write(lPipedOS);
  lPipedOS.close();
  return lStringOS.str();
}


/*!
 *  \brief Return the string tagging the type of data used as ephemeral constant.
 *  \return String tagging the type of data returned.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
template <class T>
std::string Beagle::GP::EphemeralT<T>::getReturnType() const
{
#if Beagle_UseRTTI == 1
  return std::string(typeid(T).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::TokenT");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Get the value of the ephemeral constant.
 *  \param outValue Object containing the value of the ephemeral constant.
 *  \throw InternalException If the constant value is missing.
 */
template <class T>
void Beagle::GP::EphemeralT<T>::getValue(Object& outValue)
{
  if(!mValue) throw Beagle_InternalExceptionM("Could not execute as the constant value is missing!");
  T& lValue = castObjectT<T&>(outValue);
  lValue = *mValue;
}


/*!
 *  \brief Give a referene to the ephemeral. If the value is NULL, generate a new ephemeral.
 *  \return Handle to the actual ephemeral, or a new ephemeral if the value is missing (NULL).
 */
template <class T>
Beagle::GP::Primitive::Handle Beagle::GP::EphemeralT<T>::giveReference(Beagle::GP::Context& ioContext)
{
  if(!mValue) return generate(getName(), ioContext);
  return this;
}

/*!
 *  \brief Execute the ephemeral constant operation by copying the value.
 *  \param outDatum Result of the execution, the value of the constant.
 *  \param ioContext Evolutionary context.
 *  \throw InternalException If the constant value is missing.
 */
template <class T>
void Beagle::GP::EphemeralT<T>::execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext)
{
  if(!mValue) throw Beagle_InternalExceptionM("Could not execute as the constant value is missing!");
  T& lResult = castObjectT<T&>(outDatum);
  lResult = *mValue;
}


/*!
 *  \brief Set the attribute, in this case the ephemeral constant value.
 *  \param inAttribute Serialized ephemeral constant value.
 *  \throw InternalException If the constant value is missing.
 */
template <class T>
void Beagle::GP::EphemeralT<T>::setAttribute(std::string inAttribute)
{
  if(mValue == NULL ) {
    if(inAttribute.empty()) return;
    else throw Beagle_InternalExceptionM(
     "Could not read the attribute as the constant value is missing!");
  }
  std::istringstream lStringIS(inAttribute);
  PipedInputStream lPipedIS(lStringIS);
  mValue->read(lPipedIS);
  lPipedIS.close();
}


/*!
 *  \brief Set the value of the ephemeral constant.
 *  \param inValue Object containing the new value of the ephemeral constant.
 *  \throw InternalException If the constant value is missing.
 */
template <class T>
void Beagle::GP::EphemeralT<T>::setValue(const Object& inValue)
{
  if(!mValue) throw Beagle_InternalExceptionM("Could not execute as the constant value is missing!");
  const T& lValue = castObjectT<const T&>(inValue);
  *mValue = lValue;
}


#endif // Beagle_GP_EphemeralT_hpp

