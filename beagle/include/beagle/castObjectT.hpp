/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/castObjectT.hpp
 *  \brief  Implementation of castObjectT templated functions.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2002/10/15 20:54:56 $
 */

#ifndef Beagle_castObjectT_hpp
#define Beagle_castObjectT_hpp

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
inline CastPointerType castObjectT(Beagle::Object* inObject)
{
#ifdef NDEBUG
  return static_cast<CastPointerType>(inObject);
#else // NDEBUG
#ifdef HAVE_DYNAMIC_CAST
  return dynamic_cast<CastPointerType>(inObject);
#else // HAVE_DYNAMIC_CAST
  return static_cast<CastPointerType>(inObject);
#endif // HAVE_DYNAMIC_CAST
#endif // NDEBUG
}


/*!
 *  \brief  Cast a Beagle::Object constant pointer into a CastType constant pointer.
 *  \param  inObject Object constant pointer to be casted.
 *  \return Casted constant pointer to the object.
 *
 *  If RTTI is enabled and the typecast is invalid, the function return a NULL pointer.
 */
template <class CastPointerType>
inline CastPointerType castObjectT(const Beagle::Object* inObject)
{
#ifdef NDEBUG
  return static_cast<CastPointerType>(inObject);
#else // NDEBUG
#ifdef HAVE_DYNAMIC_CAST
  return dynamic_cast<CastPointerType>(inObject);
#else // HAVE_DYNAMIC_CAST
  return static_cast<CastPointerType>(inObject);
#endif // HAVE_DYNAMIC_CAST
#endif // NDEBUG
}


/*!
 *  \brief  Cast a Beagle::Object reference into a CastType reference.
 *  \param  inObject Object reference to be casted.
 *  \return Casted reference to the object.
 *  \throw  Beagle::BadCastException If RTTI is enabled and the typecast is invalid.
 */
template <class CastRefType>
inline CastRefType castObjectT(Beagle::Object& inObject)
{
#ifdef NDEBUG
  return static_cast<CastRefType>(inObject);
#else // NDEBUG
#ifdef HAVE_DYNAMIC_CAST
  try {
    return dynamic_cast<CastRefType>(inObject);
  } catch(...) {
    std::string lMessage("Unable to cast object reference into desired type! ");
    lMessage += "Type of the object to cast: ";
    lMessage += typeid(inObject).name();
    lMessage += ", \t";
    lMessage += "Desired type cast: ";
    lMessage += typeid(CastRefType).name();
    lMessage += ".";
    throw Beagle_BadCastExceptionM(lMessage);
  }
  return static_cast<CastRefType>(inObject);
#else // HAVE_DYNAMIC_CAST
  return static_cast<CastRefType>(inObject);
#endif // HAVE_DYNAMIC_CAST
#endif // NDEBUG
}


/*!
 *  \brief  Cast a Beagle::Object constant reference into a CastType constant reference.
 *  \param  inObject Object constant reference to be casted.
 *  \return Casted constant reference to the object.
 *  \throw  Beagle::BadCastException If RTTI is enabled and the typecast is invalid.
 */
template <class CastConstRefType>
inline CastConstRefType castObjectT(const Beagle::Object& inObject)
{
#ifdef NDEBUG
  return static_cast<CastConstRefType>(inObject);
#else // NDEBUG
#ifdef HAVE_DYNAMIC_CAST
  try {
    return dynamic_cast<CastConstRefType>(inObject);
  } catch(...) {
    std::string lMessage("Unable to cast object reference into desired type! ");
    lMessage += "Type of the object to cast: ";
    lMessage += typeid(inObject).name();
    lMessage += ", \t";
    lMessage += "Desired type cast: ";
    lMessage += typeid(CastConstRefType).name();
    lMessage += ".";
    throw Beagle_BadCastExceptionM(lMessage);
  }
  return static_cast<CastConstRefType>(inObject);
#else // HAVE_DYNAMIC_CAST
  return static_cast<CastConstRefType>(inObject);
#endif // HAVE_DYNAMIC_CAST
#endif // NDEBUG
}


/*!
 *  \brief  Cast a Beagle::Object smart pointer into a CastType handle type.
 *  \param  inObject Object smart pointer to be casted.
 *  \return Casted smart pointer to the object.
 *  \throw  Beagle::BadCastException If RTTI is enabled and the typecast is invalid.
 */
template <class CastType>
inline typename CastType::Handle& castHandleT(Beagle::Object::Handle& inObject)
{
#ifdef NDEBUG
  return static_cast<typename CastType::Handle&>(inObject);
#else // NDEBUG
#ifdef HAVE_DYNAMIC_CAST
  if(inObject.getPointer()) {
    if( dynamic_cast<CastType*>(inObject.getPointer()) == NULL ) {
      std::string lMessage("Unable to cast object handle into desired type! ");
      lMessage += "Type of the object to cast: ";
      lMessage += typeid(*inObject).name();
      lMessage += ", \t";
      lMessage += "Desired type cast: ";
      lMessage += typeid(CastType).name();
      lMessage += ".";
      throw Beagle_BadCastExceptionM(lMessage);
    }
  }
  return static_cast<typename CastType::Handle&>(inObject);
#else // HAVE_DYNAMIC_CAST
  return static_cast<typename CastType::Handle&>(inObject);
#endif // HAVE_DYNAMIC_CAST
#endif // NDEBUG
}


/*!
 *  \brief  Cast a constant Beagle::Object smart pointer into a constant CastType handle type.
 *  \param  inObject Constant Object smart pointer to be casted.
 *  \return Casted constant smart pointer to the object.
 *  \throw  Beagle::BadCastException If RTTI is enabled and the typecast is invalid.
 */
template <class CastType>
inline const typename CastType::Handle& castHandleT(const Beagle::Object::Handle& inObject)
{
#ifdef NDEBUG
  return static_cast<const typename CastType::Handle&>(inObject);
#else // NDEBUG
#ifdef HAVE_DYNAMIC_CAST
  if(inObject.getPointer()) {
    if( dynamic_cast<const CastType*>(inObject.getPointer()) == NULL ) {
      std::string lMessage("Unable to cast object handle into desired type! ");
      lMessage += "Type of the object to cast: ";
      lMessage += typeid(*inObject).name();
      lMessage += ", \t";
      lMessage += "Desired type cast: ";
      lMessage += typeid(CastType).name();
      lMessage += ".";
      throw Beagle_BadCastExceptionM(lMessage);
    }
  }
  return static_cast<const typename CastType::Handle&>(inObject);
#else // HAVE_DYNAMIC_CAST
  return static_cast<const typename CastType::Handle&>(inObject);
#endif // HAVE_DYNAMIC_CAST
#endif // NDEBUG
}

}

#endif // Beagle_castObjectT_hpp
