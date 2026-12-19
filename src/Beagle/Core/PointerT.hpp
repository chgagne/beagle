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
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/Core/PointerT.hpp
 *  \brief  Definition of class template PointerT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::PointerT, the typed smart pointer from which every
 *  \c Handle type of the library is made.
 */

#ifndef Beagle_Core_PointerT_hpp
#define Beagle_Core_PointerT_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"

#include <utility>


namespace Beagle
{

/*!
 *  \class PointerT Beagle/Core/PointerT.hpp "Beagle/Core/PointerT.hpp"
 *  \brief Smart pointer to a \p T, derived from the handle type of \p T's base class.
 *  \tparam T Class pointed to, a subclass of Beagle::Object.
 *  \tparam BaseType Handle type of the base class of \p T (\c Base::Handle), from
 *    which this handle derives; Beagle::Pointer for a direct subclass of Object.
 *  \ingroup Core
 *  \ingroup ObjPt
 *
 *  PointerT adds no data and no reference counting of its own: everything is
 *  done by Beagle::Pointer. It only changes the types, so that the
 *  dereferencing operators and getPointer() return \p T instead of
 *  Beagle::Object. Since each class's handle derives from its base class's
 *  handle, the handles follow the class hierarchy:
 *  \verbatim
    Beagle::Pointer                                         (Object::Handle)
      PointerT<NamedObject, Object::Handle>                 (NamedObject::Handle)
        PointerT<Operator, NamedObject::Handle>             (Operator::Handle)
          PointerT<BreederOp, Operator::Handle>             (BreederOp::Handle)
            PointerT<EC::SelectionOp, BreederOp::Handle>    (EC::SelectionOp::Handle)
    \endverbatim
 *  An \c EC::SelectionOp::Handle can thus be passed where an
 *  \c Operator::Handle or an \c Object::Handle is expected. Going down the
 *  hierarchy needs Beagle::castHandleT. See \ref ObjPt.
 *
 *  The conversions to \p T are \c static_cast, unchecked: a PointerT built
 *  from a plain pointer can only receive a \p T, but one obtained by casting a
 *  base handle is only as correct as that cast.
 *
 *  \sa Beagle::Pointer, Beagle::castHandleT, Beagle::AllocatorT, Beagle::ContainerT
 */
template <class T, class BaseType>
class PointerT : public BaseType
{

public:

	/*!
	 *  \brief Constructs a NULL pointer.
	 */
	inline PointerT()
	{ }

	/*!
	 *  \brief Constructs a pointer to an object, incrementing its reference count.
	 *  \param inObjPtr Object to point to, created with \c new; NULL gives a NULL pointer.
	 *
	 *  Not \c explicit: a \c new expression converts to a handle implicitly, as in
	 *  <tt>MyOp::Handle lOp = new MyOp;</tt>.
	 */
	inline PointerT(const T* inObjPtr) :
		BaseType(inObjPtr)
	{ }

	/*!
	 *  \brief Constructs a pointer to the same object as another one.
	 *  \param inPointerT Pointer copied; the object's reference count is incremented.
	 */
	inline PointerT(const PointerT<T, BaseType>& inPointerT) :
		BaseType(inPointerT)
	{ }

	/*!
	 *  \brief Constructs a pointer that takes the object of another one, without counting.
	 *  \param ioPointerT Pointer moved from; it is NULL afterwards.
	 *
	 *  See Beagle::Pointer::Pointer(Pointer&&).
	 */
	inline PointerT(PointerT<T, BaseType>&& ioPointerT) noexcept :
		BaseType(std::move(ioPointerT))
	{ }

	/*!
	 *  \brief Releases the object (in Beagle::Pointer's destructor).
	 */
	inline ~PointerT()
	{ }

	/*!
	 *  \brief Points to another object, releasing the current one.
	 *  \param inObjPtr Object to point to, created with \c new, or NULL.
	 *  \return This pointer.
	 */
	inline PointerT<T, BaseType>& operator=(const T* inObjPtr)
	{
		Beagle_StackTraceBeginM();
		BaseType::operator=(inObjPtr);
		return *this;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Points to the object of another pointer, releasing the current one.
	 *  \param inPointerT Pointer copied.
	 *  \return This pointer.
	 */
	inline PointerT<T, BaseType>& operator=(const PointerT<T, BaseType>& inPointerT)
	{
		Beagle_StackTraceBeginM();
		BaseType::operator=(inPointerT);
		return *this;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Takes the object of another pointer without counting it, releasing the current one.
	 *  \param ioPointerT Pointer moved from; it is NULL afterwards, unless it is this pointer.
	 *  \return This pointer.
	 *
	 *  See Beagle::Pointer::operator=(Pointer&&).
	 */
	inline PointerT<T, BaseType>& operator=(PointerT<T, BaseType>&& ioPointerT) noexcept
	{
		BaseType::operator=(std::move(ioPointerT));
		return *this;
	}

	/*!
	 *  \brief Returns the object pointed to, as a \p T.
	 *  \return Reference to the object.
	 *  \throw Beagle::AssertException In Debug builds, if the pointer is NULL.
	 */
	inline T& operator*()
	{
		Beagle_StackTraceBeginM();
		return static_cast<T&>(Beagle::Pointer::operator*());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the object pointed to, as a constant \p T.
	 *  \return Constant reference to the object.
	 *  \throw Beagle::AssertException In Debug builds, if the pointer is NULL.
	 */
	inline const T& operator*() const
	{
		Beagle_StackTraceBeginM();
		return static_cast<const T&>(Beagle::Pointer::operator*());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Gives member access to the object pointed to, as a \p T.
	 *  \return Plain pointer to the object.
	 *  \throw Beagle::AssertException In Debug builds, if the pointer is NULL.
	 */
	inline T* operator->()
	{
		Beagle_StackTraceBeginM();
		return static_cast<T*>(Beagle::Pointer::operator->());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Gives member access to the object pointed to, as a constant \p T.
	 *  \return Constant plain pointer to the object.
	 *  \throw Beagle::AssertException In Debug builds, if the pointer is NULL.
	 */
	inline const T* operator->() const
	{
		Beagle_StackTraceBeginM();
		return static_cast<const T*>(Beagle::Pointer::operator->());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether this pointer points to a given address.
	 *  \param inObjPtr Object pointer compared; NULL tests for a NULL pointer.
	 *  \return True if both are the same address (or both NULL).
	 */
	inline bool operator==(const T* inObjPtr) const
	{
		Beagle_StackTraceBeginM();
		return Beagle::Pointer::operator==(inObjPtr);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether two pointers point to the same object.
	 *  \param inPointerT Pointer compared.
	 *  \return True if both point to the same object (or are both NULL).
	 */
	inline bool operator==(const PointerT<T, BaseType>& inPointerT) const
	{
		Beagle_StackTraceBeginM();
		return Beagle::Pointer::operator==(inPointerT);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether this pointer points elsewhere than a given address.
	 *  \param inObjPtr Object pointer compared; NULL tests for a non-NULL pointer.
	 *  \return The negation of operator==().
	 */
	inline bool operator!=(const T* inObjPtr) const
	{
		Beagle_StackTraceBeginM();
		return Beagle::Pointer::operator!=(inObjPtr);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether two pointers point to different objects.
	 *  \param inPointerT Pointer compared.
	 *  \return The negation of operator==().
	 */
	inline bool operator!=(const PointerT<T, BaseType>& inPointerT) const
	{
		Beagle_StackTraceBeginM();
		return Beagle::Pointer::operator!=(inPointerT);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the plain pointer to the object, as a \p T, without changing its reference count.
	 *  \return Plain pointer to the object, or NULL.
	 */
	inline T* getPointer()
	{
		Beagle_StackTraceBeginM();
		return static_cast<T*>(Beagle::Pointer::getPointer());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the plain pointer to the object, as a constant \p T.
	 *  \return Constant plain pointer to the object, or NULL.
	 */
	inline const T* getPointer() const
	{
		Beagle_StackTraceBeginM();
		return static_cast<const T*>(Beagle::Pointer::getPointer());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Exchanges the objects of two handles of the same type, without changing any reference count.
	 *  \param ioOther Handle that receives this handle's object and gives its own.
	 *
	 *  See Beagle::Pointer::swap(). Taking only a handle of the same type keeps
	 *  each handle pointing to a \p T; it hides the swaps of the base handles.
	 */
	inline void swap(PointerT<T, BaseType>& ioOther) noexcept
	{
		Beagle::Pointer::swap(ioOther);
	}
};

}

#endif // Beagle_Core_PointerT_hpp
