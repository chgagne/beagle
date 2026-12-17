/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/castObjectT.hpp
 *  \brief  Implementation of castObjectT templated functions.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::castObjectT() and Beagle::castHandleT(), the downcasts from
 *  Beagle::Object pointers, references and handles to a derived type, checked
 *  in Debug builds and unchecked otherwise.
 *
 *  Every cast has two behaviours, chosen at compile time:
 *  | Build | Pointer | Reference | Handle |
 *  |---|---|---|---|
 *  | Debug (BEAGLE_NDEBUG not defined) | `dynamic_cast`: NULL if the object is not of the type | `dynamic_cast`: Beagle::BadCastException if not of the type | checked with `dynamic_cast`: Beagle::BadCastException if not of the type; a NULL handle passes |
 *  | Release (BEAGLE_NDEBUG defined) | `static_cast`, unchecked | `static_cast`, unchecked | `static_cast`, unchecked |
 *  BEAGLE_NDEBUG is defined by the Beagle::Core target in every configuration
 *  but Debug, and `Beagle/config.hpp` always defines BEAGLE_HAVE_DYNAMIC_CAST;
 *  without it, the Debug build would also use `static_cast`. In a Release build
 *  a cast to the wrong type is undefined behaviour: a crash that looks unrelated
 *  is worth a Debug run, which turns it into an exception that names both types
 *  (as mangled by `typeid(...).name()`).
 */

#ifndef Beagle_Core_castObjectT_hpp
#define Beagle_Core_castObjectT_hpp

#include <typeinfo>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/BadCastException.hpp"


namespace Beagle
{


/*!
 *  \brief   Casts a Beagle::Object pointer to a pointer of a derived type.
 *  \tparam  CastPointerType Pointer type wanted, such as `Beagle::Individual*`.
 *  \param   inObject Pointer cast.
 *  \return  The pointer, as a \p CastPointerType. In a Debug build, NULL if the
 *    object is not of that type; in a Release build the cast is not checked.
 *  \relates Beagle::Object
 *  \ingroup ObjPt
 */
template <class CastPointerType>
inline CastPointerType castObjectT(Beagle::Object* inObject)
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_NDEBUG
	return static_cast<CastPointerType>(inObject);
#else // BEAGLE_NDEBUG
#ifdef BEAGLE_HAVE_DYNAMIC_CAST
	return dynamic_cast<CastPointerType>(inObject);
#else // BEAGLE_HAVE_DYNAMIC_CAST
	return static_cast<CastPointerType>(inObject);
#endif // BEAGLE_HAVE_DYNAMIC_CAST
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Casts a const Beagle::Object pointer to a const pointer of a derived type.
 *  \tparam  CastPointerType Pointer type wanted, such as `const Beagle::Individual*`.
 *  \param   inObject Pointer cast.
 *  \return  The pointer, as a \p CastPointerType. In a Debug build, NULL if the
 *    object is not of that type; in a Release build the cast is not checked.
 *  \relates Beagle::Object
 *  \ingroup ObjPt
 */
template <class CastPointerType>
inline CastPointerType castObjectT(const Beagle::Object* inObject)
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_NDEBUG
	return static_cast<CastPointerType>(inObject);
#else // BEAGLE_NDEBUG
#ifdef BEAGLE_HAVE_DYNAMIC_CAST
	return dynamic_cast<CastPointerType>(inObject);
#else // BEAGLE_HAVE_DYNAMIC_CAST
	return static_cast<CastPointerType>(inObject);
#endif // BEAGLE_HAVE_DYNAMIC_CAST
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Casts a Beagle::Object reference to a reference of a derived type.
 *  \tparam  CastRefType Reference type wanted, such as `Beagle::Individual&`.
 *  \param   inObject Object cast.
 *  \return  The object, as a \p CastRefType.
 *  \throw   Beagle::BadCastException In a Debug build, if the object is not of that
 *    type; the message names both types. In a Release build the cast is not checked.
 *  \relates Beagle::Object
 *  \ingroup ObjPt
 */
template <class CastRefType>
inline CastRefType castObjectT(Beagle::Object& inObject)
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_NDEBUG
	return static_cast<CastRefType>(inObject);
#else // BEAGLE_NDEBUG
#ifdef BEAGLE_HAVE_DYNAMIC_CAST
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
#else // BEAGLE_HAVE_DYNAMIC_CAST
	return static_cast<CastRefType>(inObject);
#endif // BEAGLE_HAVE_DYNAMIC_CAST
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Casts a const Beagle::Object reference to a const reference of a derived type.
 *  \tparam  CastConstRefType Reference type wanted, such as `const Beagle::Individual&`.
 *  \param   inObject Object cast.
 *  \return  The object, as a \p CastConstRefType.
 *  \throw   Beagle::BadCastException In a Debug build, if the object is not of that
 *    type; the message names both types. In a Release build the cast is not checked.
 *  \relates Beagle::Object
 *  \ingroup ObjPt
 *
 *  The isEqual() and isLess() methods of Beagle objects use it to reach the
 *  derived type of their argument.
 */
template <class CastConstRefType>
inline CastConstRefType castObjectT(const Beagle::Object& inObject)
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_NDEBUG
	return static_cast<CastConstRefType>(inObject);
#else // BEAGLE_NDEBUG
#ifdef BEAGLE_HAVE_DYNAMIC_CAST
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
#else // BEAGLE_HAVE_DYNAMIC_CAST
	return static_cast<CastConstRefType>(inObject);
#endif // BEAGLE_HAVE_DYNAMIC_CAST
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Casts a Beagle::Object handle to the handle type of a derived class.
 *  \tparam  CastType Class wanted, such as Beagle::Individual; the result is a
 *    `CastType::Handle`.
 *  \param   inObject Handle cast.
 *  \return  A reference to \p inObject itself, seen as a `CastType::Handle`: no new
 *    handle is made and the reference count does not change.
 *  \throw   Beagle::BadCastException In a Debug build, if the handle is not NULL and
 *    the object is not a \p CastType; the message names both types. In a Release
 *    build the cast is not checked.
 *  \relates Beagle::Object
 *  \ingroup ObjPt
 *
 *  This is the usual way to read a typed value from a generic container, for
 *  example `castHandleT<UIntArray>(lRegister["ec.pop.size"])`. A NULL handle casts
 *  to a NULL handle.
 */
template <class CastType>
inline typename CastType::Handle& castHandleT(Beagle::Object::Handle& inObject)
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_NDEBUG
	return static_cast<typename CastType::Handle&>(inObject);
#else // BEAGLE_NDEBUG
#ifdef BEAGLE_HAVE_DYNAMIC_CAST
	if(inObject.getPointer()) {
		if(dynamic_cast<CastType*>(inObject.getPointer()) == NULL) {
			std::string lMessage("Unable to cast object handle into desired type! ");
			lMessage += "Type of the object to cast: ";
			const Beagle::Object& lObject = *inObject.getPointer();
			lMessage += typeid(lObject).name();
			lMessage += ", \t";
			lMessage += "Desired type cast: ";
			lMessage += typeid(CastType).name();
			lMessage += ".";
			throw Beagle_BadCastExceptionM(lMessage);
		}
	}
	return static_cast<typename CastType::Handle&>(inObject);
#else // BEAGLE_HAVE_DYNAMIC_CAST
	return static_cast<typename CastType::Handle&>(inObject);
#endif // BEAGLE_HAVE_DYNAMIC_CAST
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}


/*!
 *  \brief   Casts a const Beagle::Object handle to the const handle type of a derived class.
 *  \tparam  CastType Class wanted; the result is a `const CastType::Handle&`.
 *  \param   inObject Handle cast.
 *  \return  A reference to \p inObject itself, seen as a `CastType::Handle`.
 *  \throw   Beagle::BadCastException In a Debug build, if the handle is not NULL and
 *    the object is not a \p CastType; the message names both types. In a Release
 *    build the cast is not checked.
 *  \relates Beagle::Object
 *  \ingroup ObjPt
 */
template <class CastType>
inline const typename CastType::Handle& castHandleT(const Beagle::Object::Handle& inObject)
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_NDEBUG
	return static_cast<const typename CastType::Handle&>(inObject);
#else // BEAGLE_NDEBUG
#ifdef BEAGLE_HAVE_DYNAMIC_CAST
	if(inObject.getPointer()) {
		if(dynamic_cast<const CastType*>(inObject.getPointer()) == NULL) {
			std::string lMessage("Unable to cast object handle into desired type! ");
			lMessage += "Type of the object to cast: ";
			const Beagle::Object& lObject = *inObject.getPointer();
			lMessage += typeid(lObject).name();
			lMessage += ", \t";
			lMessage += "Desired type cast: ";
			lMessage += typeid(CastType).name();
			lMessage += ".";
			throw Beagle_BadCastExceptionM(lMessage);
		}
	}
	return static_cast<const typename CastType::Handle&>(inObject);
#else // BEAGLE_HAVE_DYNAMIC_CAST
	return static_cast<const typename CastType::Handle&>(inObject);
#endif // BEAGLE_HAVE_DYNAMIC_CAST
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}

}

#endif // Beagle_Core_castObjectT_hpp
