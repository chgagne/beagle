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
 *  \file    beagle/GP/TokenT.hpp
 *  \brief   Definition of the templated class GP::TokenT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/13 04:07:00 $
 */

#ifndef Beagle_GP_TokenT_hpp
#define Beagle_GP_TokenT_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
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
 *  \brief GP simple token terminal primitive class.
 *  \param T Type of the token contained.
 */
template <class T>
class TokenT : public Primitive {

public:

  // Standard Beagle Object member types.
  //! GP::TokenT allocator type.
  typedef AllocatorT<TokenT<T>,Primitive::Alloc>
          Alloc;
  //! GP::TokenT handle type.
  typedef PointerT<TokenT<T>,Primitive::Handle>
          Handle;
  //! GP::TokenT bag type.
  typedef ContainerT<TokenT<T>,Primitive::Bag>
          Bag;

  explicit TokenT(const char* inName="Token");
  explicit TokenT(const char* inName, const T& inToken);
  virtual ~TokenT() { }

  virtual std::string getReturnType() const;
  virtual void        getValue(Object& outValue);
  virtual void        execute(GP::Datum& outDatum, GP::Context& ioContext);
  virtual void        setValue(const Object& inValue);

  /*!
   *  \brief Get the value of the token (const version).
   *  \return The token value.
   */
  inline const T& getToken() const
  {
    return mToken;
  }

  /*!
   *  \brief Get the value of the token.
   *  \return The token value.
   */
  inline T& getToken()
  {
    return mToken;
  }

  /*!
   *  \brief Set the value of the token.
   *  \param inToken Value of the token.
   */
  inline void setToken(const T& inToken)
  {
    mToken = inToken;
  }

protected:
  T mToken;  //!< Value of the token.

};

}
}


/*!
 *  \brief Construct a new token terminal primitive.
 *  \param inName Name of the token terminal primitive.
 */
template <class T>
Beagle::GP::TokenT<T>::TokenT(const char* inName) :
  Beagle::GP::Primitive(0, inName)
{ }


/*!
 *  \brief Construct a new token terminal primitive.
 *  \param inName Name of the token terminal primitive.
 *  \param inToken Initial value of the token terminal.
 */
template <class T>
Beagle::GP::TokenT<T>::TokenT(const char* inName, const T& inToken) :
  Beagle::GP::Primitive(0, inName),
  mToken(inToken)
{ }


/*!
 *  \brief Return the string tagging the type of data returned but the primitive TokenT.
 *  \return String tagging the type of data returned.
 *  \throw InternalException If RTTI is disabled and the method is not properly overdefined.
 */
template <class T>
std::string Beagle::GP::TokenT<T>::getReturnType() const
{
#if Beagle_UseRTTI == 1
  return std::string(typeid(T).name());
#else  // Beagle_UseRTTI == 1
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::TokenT");
  return std::string("");
#endif // Beagle_UseRTTI == 1
}


/*!
 *  \brief Get the primitive value.
 *  \param outValue Object in which the actual primitive value is written.
 */
template <class T>
void Beagle::GP::TokenT<T>::getValue(Beagle::Object& outValue)
{
  T& lValue = castObjectT<T&>(outValue);
  lValue = mToken;
}


/*!
 *  \brief Execute the characteristic operation of the token terminal.
 *  \param outDatum Result of the operation (copy of the token).
 *  \param ioContext Evolutionary context.
 */
template <class T>
void Beagle::GP::TokenT<T>::execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext)
{
  T& lResult = castObjectT<T&>(outDatum);
  lResult = mToken;
}


/*!
 *  \brief Set the value of the variable, in this case the value of the token.
 *  \param inVariable Value of the variable.
 */
template <class T>
void Beagle::GP::TokenT<T>::setValue(const Beagle::Object& inValue)
{
  const T& lValue = castObjectT<const T&>(inValue);
  mToken = lValue;
}


#endif // Beagle_GP_TokenT_hpp
