/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    object_cast.hpp
 *  \brief   Implementation of object_cast templated functions.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 20, 2001
 *
 *  $Id: object_cast.hpp,v 1.6 2002/03/20 20:59:53 cgagne Exp cgagne $
 */

#ifndef Beagle_object_cast_hpp
#define Beagle_object_cast_hpp

#include <typeinfo>
#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/BadCastException.hpp"


namespace Beagle {


/*!
 *  \brief  Cast a Beagle::Object pointer into a CastType pointer.
 *  \param  inObject Object pointer to be casted.
 *  \return Casted pointer to the object.
 *
 *  If RTTI is enabled and the typecast is invalid, the function return a NULL pointer.
 */
template <class CastPointerType>
inline CastPointerType Beagle::object_cast(Beagle::Object* inObject)
{
#if ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  return dynamic_cast<CastPointerType>(inObject);
#else  // ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  return static_cast<CastPointerType>(inObject);
#endif // ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
}


/*!
 *  \brief  Cast a Beagle::Object constant pointer into a CastType constant pointer.
 *  \param  inObject Object constant pointer to be casted.
 *  \return Casted constant pointer to the object.
 *
 *  If RTTI is enabled and the typecast is invalid, the function return a NULL pointer.
 */
template <class CastPointerType>
inline CastPointerType Beagle::object_cast(const Beagle::Object* inObject)
{
#if ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  return dynamic_cast<CastPointerType>(inObject);
#else  // ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  return static_cast<CastPointerType>(inObject);
#endif // ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
}


/*!
 *  \brief  Cast a Beagle::Object reference into a CastType reference.
 *  \param  inObject Object reference to be casted.
 *  \return Casted reference to the object.
 *  \throw  Beagle::BadCastException If RTTI is enabled and the typecast is invalid.
 */
template <class CastRefType>
inline CastRefType Beagle::object_cast(Beagle::Object& inObject)
{
#if ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  try {
    return dynamic_cast<CastRefType>(inObject);
  } catch(...) {
    std::string lMessage("Unable to cast object reference into desired type! ");
    lMessage += std::string("Type of the object to cast: ");
    lMessage += std::string(typeid(inObject).name()) + std::string(", \t");
    lMessage += std::string("Desired type cast: ");
    lMessage += std::string(typeid(CastRefType).name()) + std::string(".");
    throw Beagle_BadCastExceptionM(lMessage);
  }
#endif // ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  return static_cast<CastRefType>(inObject);
}


/*!
 *  \brief  Cast a Beagle::Object constant reference into a CastType constant reference.
 *  \param  inObject Object constant reference to be casted.
 *  \return Casted constant reference to the object.
 *  \throw  Beagle::BadCastException If RTTI is enabled and the typecast is invalid.
 */
template <class CastConstRefType>
inline CastConstRefType Beagle::object_cast(const Beagle::Object& inObject)
{
#if ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  try {
    return dynamic_cast<CastConstRefType>(inObject);
  } catch(...) {
    std::string lMessage("Unable to cast object reference into desired type! ");
    lMessage += std::string("Type of the object to cast: ");
    lMessage += std::string(typeid(inObject).name()) + std::string(", \t");
    lMessage += std::string("Desired type cast: ");
    lMessage += std::string(typeid(CastConstRefType).name()) + std::string(".");
    throw Beagle_BadCastExceptionM(lMessage);
  }
#endif // ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  return static_cast<CastConstRefType>(inObject);
}


/*!
 *  \brief  Cast a Beagle::Object smart pointer into a CastType handle type.
 *  \param  inObject Object smart pointer to be casted.
 *  \return Casted smart pointer to the object.
 *  \throw  Beagle::BadCastException If RTTI is enabled and the typecast is invalid.
 */
template <class CastType>
inline typename CastType::Handle& Beagle::object_cast(Beagle::Object::Handle& inObject)
{
#if ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  if(inObject.getPointer()) {
    if( dynamic_cast<CastType*>(inObject.getPointer()) == NULL ) {
      std::string lMessage("Unable to cast object handle into desired type! ");
      lMessage += std::string("Type of the object to cast: ");
      lMessage += std::string(typeid(*inObject).name()) + std::string(", \t");
      lMessage += std::string("Desired type cast: ");
      lMessage += std::string(typeid(CastType).name()) + std::string(".");
      throw Beagle_BadCastExceptionM(lMessage);
    }
  }
#endif  // ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  return static_cast<typename CastType::Handle&>(inObject);
}


/*!
 *  \brief  Cast a constant Beagle::Object smart pointer into a constant CastType handle type.
 *  \param  inObject Constant Object smart pointer to be casted.
 *  \return Casted constant smart pointer to the object.
 *  \throw  Beagle::BadCastException If RTTI is enabled and the typecast is invalid.
 */
template <class CastType>
inline const typename CastType::Handle&
Beagle::object_cast(const Beagle::Object::Handle& inObject)
{
#if ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  if(inObject.getPointer()) {
    if( dynamic_cast<const CastType*>(inObject.getPointer()) == NULL ) {
      std::string lMessage("Unable to cast object handle into desired type! ");
      lMessage += std::string("Type of the object to cast: ");
      lMessage += std::string(typeid(*inObject).name()) + std::string(", \t");
      lMessage += std::string("Desired type cast: ");
      lMessage += std::string(typeid(CastType).name()) + std::string(".");
      throw Beagle_BadCastExceptionM(lMessage);
    }
  }
#endif  // ( Beagle_NoDebug == 0 ) & ( Beagle_UseRTTI == 1 )
  return static_cast<const typename CastType::Handle&>(inObject);
}

}

#endif // Beagle_object_cast_hpp
