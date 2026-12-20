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
 *  \file   Beagle/Core/Pointer.hpp
 *  \brief  Definition of class Pointer.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Pointer, the reference-counted smart pointer to a
 *  Beagle::Object.
 */

#ifndef Beagle_Core_Pointer_hpp
#define Beagle_Core_Pointer_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AssertException.hpp"


namespace Beagle
{

/*!
 *  \class Pointer Beagle/Core/Pointer.hpp "Beagle/Core/Pointer.hpp"
 *  \brief Reference-counted smart pointer to a Beagle::Object; the type of Object::Handle.
 *  \ingroup Core
 *  \ingroup ObjPt
 *
 *  A Pointer holds a plain \c Object* and keeps the object's reference count
 *  (Object::refer(), Object::unrefer()) equal to the number of pointers to it:
 *  it refers the object when it starts pointing to it (construction,
 *  assignment) and unrefers it when it stops (assignment, destruction); the
 *  last unrefer deletes the object. The rules this implies (objects created
 *  with \c new, no cycles) are in \ref ObjPt.
 *
 *  Pointer does not derive from Beagle::Object; its only member is the plain
 *  pointer, which may be NULL. Typed handles derive from it through
 *  Beagle::PointerT and add no data member, which is what makes a derived
 *  handle usable as a base one.
 *  The comparison operators compare addresses, not object values (use
 *  Object::isEqual() for that), and there is no conversion to \c bool: test a
 *  handle with \c operator! or by comparing it to NULL.
 *
 *  A pointer built from a \c const \c Object* gives non-const access to the
 *  object: the constructor and the assignment cast the constness away.
 *
 *  Moving a pointer (move constructor, move assignment, \c std::move) hands its
 *  object over without touching the reference count and leaves the source NULL.
 *  Code that reads a handle after passing it on as an rvalue therefore sees
 *  NULL (before 4.1.0, Pointer had no move operations and the source kept its
 *  object).
 *
 *  \par Threading
 *  Reference counts are atomic, so pointers in different threads may point to
 *  the same object, be copied and be destroyed concurrently. One Pointer
 *  variable must not be assigned in a thread while another thread reads or
 *  assigns it.
 *
 *  \sa Beagle::PointerT, Beagle::castHandleT
 */
class Pointer
{

public:

	/*!
	 *  \brief Constructs a NULL pointer.
	 */
	inline Pointer() :
		mObjectPointer(NULL)
	{ }

	/*!
	 *  \brief Constructs a pointer to an object, incrementing its reference count.
	 *  \param inObjPtr Object to point to, created with \c new; NULL gives a NULL pointer.
	 */
	inline Pointer(const Object* inObjPtr) :
		mObjectPointer((inObjPtr != NULL) ? (const_cast<Object*>(inObjPtr)->refer()) : NULL)
	{ }

	/*!
	 *  \brief Constructs a pointer to the same object as another one.
	 *  \param inPointer Pointer copied; the object's reference count is incremented.
	 */
	inline Pointer(const Pointer& inPointer) :
		mObjectPointer((inPointer.getPointer() != NULL) ? (const_cast<Beagle::Object*>(inPointer.getPointer())->refer()) : NULL)
	{ }

	/*!
	 *  \brief Constructs a pointer that takes the object of another one, without counting.
	 *  \param ioPointer Pointer moved from; it is NULL afterwards.
	 *
	 *  The object keeps the same number of pointers to it, so its reference count
	 *  is not touched (no atomic operation). A moved-from pointer is NULL; it may
	 *  be assigned or destroyed. Containers and algorithms of the standard library
	 *  (\c std::vector growth, \c std::sort, \c std::swap) use this constructor.
	 */
	inline Pointer(Pointer&& ioPointer) noexcept :
		mObjectPointer(ioPointer.mObjectPointer)
	{
		ioPointer.mObjectPointer = NULL;
	}

	/*!
	 *  \brief Releases the object, which is deleted if this was its last pointer.
	 */
	inline ~Pointer()
	{
		Beagle_StackTraceBeginM();
		if(mObjectPointer != NULL) mObjectPointer->unrefer();
		mObjectPointer = NULL;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Points to another object, releasing the current one.
	 *  \param inObjPtr Object to point to, created with \c new, or NULL.
	 *  \return This pointer.
	 *
	 *  The new object is referred before the old one is released, so the
	 *  assignment is safe when the new object is owned only by the old one.
	 *  Assigning the object already pointed to changes nothing.
	 */
	inline Pointer& operator=(const Object* inObjPtr)
	{
		Beagle_StackTraceBeginM();
		if(mObjectPointer == inObjPtr) return *this;
		// Refer the new object before unrefering the old one: the new object may be
		// owned only by the old one, which unrefer would then destroy.
		Object* lOldPointer = mObjectPointer;
		if(inObjPtr)
			mObjectPointer = const_cast<Object*>(inObjPtr)->refer();
		else
			mObjectPointer = NULL;
		if(lOldPointer != NULL) lOldPointer->unrefer();
		return *this;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Points to the object of another pointer, releasing the current one.
	 *  \param inPointer Pointer copied.
	 *  \return This pointer.
	 *
	 *  Same order of operations as the assignment from an object pointer.
	 */
	inline Pointer& operator=(const Pointer& inPointer)
	{
		Beagle_StackTraceBeginM();
		if(mObjectPointer == inPointer.getPointer()) return *this;
		// Refer the new object before unrefering the old one (see operator=(const Object*)).
		Object* lOldPointer = mObjectPointer;
		if(inPointer.getPointer() != NULL)
			mObjectPointer = const_cast<Object*>(inPointer.getPointer())->refer();
		else
			mObjectPointer = NULL;
		if(lOldPointer != NULL) lOldPointer->unrefer();
		return *this;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Takes the object of another pointer without counting it, releasing the current one.
	 *  \param ioPointer Pointer moved from; it is NULL afterwards, unless it is this pointer.
	 *  \return This pointer.
	 *
	 *  The object taken keeps its reference count; only the object released is
	 *  unrefered (and deleted if that was its last pointer). It is unrefered after
	 *  the move, so the assignment is safe when the object taken is owned only by
	 *  the one released. Moving a pointer into itself changes nothing.
	 */
	inline Pointer& operator=(Pointer&& ioPointer) noexcept
	{
		if(this == &ioPointer) return *this;
		Object* lOldPointer = mObjectPointer;
		mObjectPointer = ioPointer.mObjectPointer;
		ioPointer.mObjectPointer = NULL;
		if(lOldPointer != NULL) lOldPointer->unrefer();
		return *this;
	}

	/*!
	 *  \brief Returns the object pointed to.
	 *  \return Reference to the object.
	 *  \throw Beagle::AssertException In Debug builds, if the pointer is NULL (undefined
	 *    behaviour in Release builds).
	 */
	inline Object& operator*()
	{
		Beagle_StackTraceBeginM();
		Beagle_NonNullPointerAssertM(mObjectPointer);
		return *mObjectPointer;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the object pointed to (const version).
	 *  \return Constant reference to the object.
	 *  \throw Beagle::AssertException In Debug builds, if the pointer is NULL.
	 */
	inline const Object& operator*() const
	{
		Beagle_StackTraceBeginM();
		Beagle_NonNullPointerAssertM(mObjectPointer);
		return *mObjectPointer;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Gives member access to the object pointed to.
	 *  \return Plain pointer to the object.
	 *  \throw Beagle::AssertException In Debug builds, if the pointer is NULL (undefined
	 *    behaviour in Release builds).
	 */
	inline Object* operator->()
	{
		Beagle_StackTraceBeginM();
		Beagle_NonNullPointerAssertM(mObjectPointer);
		return mObjectPointer;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Gives member access to the object pointed to (const version).
	 *  \return Constant plain pointer to the object.
	 *  \throw Beagle::AssertException In Debug builds, if the pointer is NULL.
	 */
	inline const Object* operator->() const
	{
		Beagle_StackTraceBeginM();
		Beagle_NonNullPointerAssertM(mObjectPointer);
		return mObjectPointer;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether the pointer is NULL.
	 *  \return True if the pointer is NULL.
	 */
	inline bool operator!() const
	{
		Beagle_StackTraceBeginM();
		return (!mObjectPointer);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether this pointer points to a given address.
	 *  \param inObjPtr Object pointer compared; NULL tests for a NULL pointer.
	 *  \return True if both are the same address (or both NULL).
	 */
	inline bool operator==(const Object* inObjPtr) const
	{
		Beagle_StackTraceBeginM();
		return (mObjectPointer == inObjPtr);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether two pointers point to the same object.
	 *  \param inPointer Pointer compared.
	 *  \return True if both point to the same object (or are both NULL); equal
	 *    but distinct objects compare different.
	 */
	inline bool operator==(const Pointer& inPointer) const
	{
		Beagle_StackTraceBeginM();
		return (mObjectPointer == inPointer.getPointer());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether this pointer points elsewhere than a given address.
	 *  \param inObjPtr Object pointer compared; NULL tests for a non-NULL pointer.
	 *  \return The negation of operator==().
	 */
	inline bool operator!=(const Object* inObjPtr) const
	{
		Beagle_StackTraceBeginM();
		return (mObjectPointer != inObjPtr);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether two pointers point to different objects.
	 *  \param inPointer Pointer compared.
	 *  \return The negation of operator==().
	 */
	inline bool operator!=(const Pointer& inPointer) const
	{
		Beagle_StackTraceBeginM();
		return (mObjectPointer != inPointer.getPointer());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the plain pointer to the object, without changing its reference count.
	 *  \return Plain pointer to the object, or NULL. It stays valid only while some
	 *    handle still points to the object.
	 */
	inline Object* getPointer()
	{
		Beagle_StackTraceBeginM();
		return mObjectPointer;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the plain pointer to the object (const version).
	 *  \return Constant plain pointer to the object, or NULL.
	 */
	inline const Object* getPointer() const
	{
		Beagle_StackTraceBeginM();
		return mObjectPointer;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Exchanges the objects of two pointers, without changing any reference count.
	 *  \param ioOther Pointer that receives this pointer's object and gives its own.
	 *
	 *  Each object keeps the same number of pointers to it, so the two plain
	 *  pointers are exchanged and no count is touched (no atomic operation). Used
	 *  to save and restore a handle where a copy and an assignment would cost four
	 *  count updates. A typed handle (Beagle::PointerT) has its own swap, which
	 *  only takes a handle of the same type.
	 */
	inline void swap(Pointer& ioOther) noexcept
	{
		Object* lObjectPointer = mObjectPointer;
		mObjectPointer = ioOther.mObjectPointer;
		ioOther.mObjectPointer = lObjectPointer;
	}

protected:

	/*!
	 *  \brief Sets the plain pointer without changing any reference count.
	 *  \param inObjPtr New object, or NULL. The previous object is not released.
	 *
	 *  Since 4.1.0, for handle classes that leave some references out of the count
	 *  (Beagle::UncountedPointerT); they keep the counts balanced themselves.
	 */
	inline void assignUncounted(Object* inObjPtr) noexcept
	{
		mObjectPointer = inObjPtr;
	}

private:

	Object* mObjectPointer;  //!< Object pointed to, or NULL; counted in its reference count (see Beagle::UncountedPointerT for the exception).
};

}

#endif // Beagle_Core_Pointer_hpp
