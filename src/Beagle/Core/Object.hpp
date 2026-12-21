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
 *  \file   Beagle/Core/Object.hpp
 *  \brief  Definition of the class Object and of its comparison operators.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Object, the base class of nearly every Open BEAGLE class, and
 *  the free comparison operators that call its isLess() and isEqual() methods.
 */

/*!
 *  \defgroup ObjPt Object and Pointers
 *  \ingroup Core
 *  \brief The base class Beagle::Object, its reference-counted smart pointers and the casts between them.
 *
 *  Nearly every class of Open BEAGLE derives from Beagle::Object. An object has a
 *  name (getName()), can be compared (isEqual(), isLess(), and the free operators
 *  ==, !=, <, <=, >, >= built on them), and can be written to and read from XML
 *  (write(), read(), serialize()). The base class implements none of these but
 *  getName() and serialize(): the others throw Beagle::InternalException until a
 *  subclass overrides them.
 *
 *  \par Reference counting
 *  Objects are shared through smart pointers, Beagle::Pointer and the typed
 *  Beagle::PointerT, and destroyed when the last pointer to them goes away. The
 *  count lives in the object itself (an intrusive count): Object::refer() adds
 *  one and Object::unrefer() removes one, deleting the object when the count
 *  falls to zero. A pointer calls refer() when it starts to point to an object
 *  and unrefer() when it stops (assignment, destruction). For example:
 *  \code
 *  Beagle::UInt::Handle lA = new Beagle::UInt(5);   // the UInt is created with count 0, lA makes it 1
 *  Beagle::Object::Handle lB = lA;                  // count 2
 *  lA = NULL;                                       // count 1
 *  // lB goes out of scope: count 0, the UInt is deleted
 *  \endcode
 *  Rules that follow from this design:
 *  - An object given to a pointer must have been created with \c new: the last
 *    pointer deletes it. An object on the stack or inside another object must
 *    never be put into a handle.
 *  - Once an object is held by a pointer, do not delete it yourself.
 *  - A new object, and a copy of an object (copy constructor), starts with a
 *    count of 0; assignment between objects leaves both counts unchanged.
 *  - Cycles of handles are never freed. Where two objects must refer to each
 *    other, one of the links is a plain C++ pointer (for example the System
 *    pointer of Beagle::Register).
 *  - The count is a std::atomic, so that pointers in different threads can
 *    share an object; a single pointer variable must still not be assigned by
 *    one thread while another reads it.
 *
 *  \par Objects with uncounted references
 *  A few objects are shared by a very large number of pointers in every thread:
 *  the primitives of a GP primitive set are referred to by every node of every
 *  tree, the instructions of a LinGP instruction set by every program. Counting
 *  those references makes every thread write the same count at each tree copy
 *  and destruction, which serializes the threads on that cache line. Since
 *  4.1.0, such objects have an owner, which marks them with addUncountedOwner()
 *  (the Beagle::UncountedOwner of their System, filled by
 *  Beagle::GP::PrimitiveSuperSet and Beagle::LinGP::InstructionSuperSet), and
 *  the pointers that hold them in large numbers are
 *  Beagle::UncountedPointerT (the primitive of a Beagle::GP::Node, the elements
 *  of a Beagle::LinGP::Program). Such a pointer does not count its reference
 *  when the object is marked (isUncounted()); it only reads the count word, so
 *  the cache line stays shared. Every other pointer to a marked object still
 *  counts. While marked, the object is never deleted by its pointers: the owner
 *  removes its mark with removeUncountedOwner() and deletes the object if no
 *  counted pointer remains; otherwise the last counted pointer deletes it, as
 *  for any object. The rule that follows: a tree or a program must be used and
 *  destroyed before the owner of its primitives or instructions, that is,
 *  before the System that built it is destroyed.
 *
 *  \par
 *  Layout of the count word of a marked object: bit 31 is the mark, bits 24 to
 *  30 the number of owners (an object may be marked by up to 126 owners, for
 *  example several Systems that share primitives; the value 127 means
 *  "released", see below),
 *  bits 0 to 23 the counted references. An object that is not marked uses the
 *  whole word as its count, as in 4.0.0. refer() and unrefer() add and remove
 *  1 on the word, as in 4.0.0, so a marked object, whose word is at least 2^31,
 *  never reaches 0 through them.
 *
 *  \par Checks in Debug builds
 *  refer() and unrefer() check the word they changed: for a marked object, a
 *  count that would leave bits 0 to 23 (more than 2^24 - 1 counted references,
 *  or a release that was never counted, the sign that an uncounted reference
 *  was released through a counting pointer) throws Beagle::InternalException.
 *  When its last owner releases a marked object (removeUncountedOwner()), a
 *  Debug build keeps the object allocated and marks it released (owner field
 *  127, isReleasedByOwner()) instead of letting it be deleted: a GP tree or a
 *  LinGP program used, copied or destroyed after its System is then reported by
 *  Beagle::UncountedPointerT ("used, copied or destroyed after the System
 *  ...") for each reference it did not count, whether or not other pointers
 *  still hold the object, instead of reading freed memory or unbalancing the
 *  count. Such objects are never freed
 *  in a Debug build; they stay reachable from a list kept for that purpose, so
 *  that leak checkers (LeakSanitizer, valgrind) do not report them.
 *
 *  \par Typed handles
 *  Beagle::Pointer gives access to a Beagle::Object only. The template
 *  Beagle::PointerT<T, BaseType> derives from \c BaseType, the handle type of the
 *  base class of \c T, and returns \c T from its dereferencing operators. Each
 *  class declares its own handle that way, with its allocator and container types:
 *  \code
 *  class MyOp : public Beagle::Operator {
 *  public:
 *    typedef Beagle::AllocatorT<MyOp, Beagle::Operator::Alloc> Alloc;
 *    typedef Beagle::PointerT<MyOp, Beagle::Operator::Handle> Handle;
 *    typedef Beagle::ContainerT<MyOp, Beagle::Operator::Bag> Bag;
 *    ...
 *  };
 *  \endcode
 *  The handle types therefore form the same hierarchy as the classes: a
 *  \c MyOp::Handle is an \c Operator::Handle, which is an \c Object::Handle, and
 *  can be passed wherever one of them is expected without a cast. The opposite
 *  direction, from a base handle to a derived one, uses Beagle::castHandleT;
 *  plain references and pointers use Beagle::castObjectT. These casts check the
 *  type with \c dynamic_cast in Debug builds only: on a wrong type, the handle
 *  and reference casts throw Beagle::BadCastException and the plain-pointer
 *  cast returns NULL. In Release builds they are unchecked \c static_cast, so
 *  a wrong cast is undefined behaviour.
 *
 *  A pointer can be NULL. Dereferencing a NULL pointer throws
 *  Beagle::AssertException in Debug builds and is undefined behaviour in Release
 *  builds.
 */


#ifndef Beagle_Core_Object_hpp
#define Beagle_Core_Object_hpp

#include <atomic>
#include <iostream>
#include <string>

#include "Beagle/Core/XML.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"


namespace Beagle
{

// Forward declarations.
class Allocator;
class Pointer;
class Container;

/*!
 *  \class Object Beagle/Core/Object.hpp "Beagle/Core/Object.hpp"
 *  \brief Base class of Open BEAGLE objects: name, comparison, XML input and output, and a reference count.
 *  \ingroup Core
 *  \ingroup ObjPt
 *
 *  Object declares the interface that the containers, the factory and the
 *  milestones rely on: getName(), isEqual() and isLess() (used by the free
 *  comparison operators and by sorting), read() and write() (XML), and
 *  serialize() (write() into a string). Only getName() and serialize() have a
 *  usable implementation here; isEqual(), isLess(), read() and write() throw
 *  Beagle::InternalException, so that a subclass used in a context that needs
 *  them must override them.
 *
 *  The object also holds the reference count used by Beagle::Pointer; see
 *  \ref ObjPt for the rules of memory management. The count is not copied:
 *  copies start at 0, and assignment keeps the count of the target.
 *
 *  \sa Beagle::Pointer, Beagle::PointerT, Beagle::castHandleT, Beagle::NamedObject
 */
class Object
{

public:

	//! Object allocator type.
	typedef Allocator Alloc;
	//! Object handle type.
	typedef Pointer Handle;
	//! Object bag type.
	typedef Container Bag;

	/*!
	 *  \brief Constructs an object with a reference count of 0.
	 *
	 *  Defined inline, as are the copy, the assignment and the destructor, so that
	 *  the objects that primitives build on the stack for each executed node cost
	 *  no function call.
	 */
	inline Object() :
		mRefCounter(0)
	{ }

	/*!
	 *  \brief Constructs a copy; the reference count of the copy starts at 0.
	 *  \param inOriginal Object copied; Object itself has nothing to copy from it.
	 */
	inline Object(const Object& inOriginal) :
		mRefCounter(0)
	{
		(void)inOriginal;
	}

	/*!
	 *  \brief Destroys the object; in Debug builds, checks that no pointer refers to it.
	 *
	 *  An object deleted while pointers still refer to it (deleted by hand, or
	 *  living on the stack after being put into a handle) is a programming error.
	 *  Debug builds detect it in checkNoReferenceAtDestruction(), which throws
	 *  Beagle::InternalException; since a destructor is implicitly \c noexcept,
	 *  the throw ends the program with std::terminate. Release builds do not check,
	 *  and the destructor is empty.
	 */
	inline virtual ~Object()
	{
#ifndef BEAGLE_NDEBUG
		checkNoReferenceAtDestruction();
#endif // BEAGLE_NDEBUG
	}

	/*!
	 *  \brief Assigns an object; the reference count of this object is kept.
	 *  \param inOriginal Object assigned; Object itself has nothing to copy from it.
	 *  \return This object.
	 */
	inline Object& operator=(const Object& inOriginal)
	{
		(void)inOriginal;
		return *this;
	}

	virtual const std::string& getName() const;
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual bool               isLess(const Object& inRightObj) const;
	virtual void               read(Beagle::XML::ConstIterator inIter);
	virtual std::string        serialize(bool inIndent = false, unsigned int inIndentWidth = 0) const;
	virtual void               write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the number of smart pointers that refer to this object.
	 *  \return Current value of the reference count (read atomically; it may change
	 *    at once if other threads hold pointers to the object). For an object with
	 *    uncounted references (isUncounted()), the count of the pointers that do
	 *    count it: the handles held by Beagle::UncountedPointerT (GP tree nodes,
	 *    LinGP programs) are not included, and the owner marks are masked.
	 *
	 *  Meant for tests and diagnostics: the library does not read it.
	 */
	inline unsigned int getRefCounter() const
	{
		const unsigned int lValue = mRefCounter.load();
		return ((lValue & eUncountedFlag) != 0) ? (lValue & eOwnedCountMask) : lValue;
	}

	/*!
	 *  \brief Tells whether references to this object held by Beagle::UncountedPointerT
	 *    are left out of its count.
	 *  \return True while at least one owner holds the object (addUncountedOwner()).
	 *
	 *  Read with relaxed ordering by Beagle::UncountedPointerT on each copy and
	 *  destruction; the mark changes only when an owner takes or gives up the
	 *  object, which happens outside parallel regions.
	 */
	inline bool isUncounted() const
	{
		return (mRefCounter.load(std::memory_order_relaxed) & eUncountedFlag) != 0;
	}

	/*!
	 *  \brief Tells whether the last owner of this object has released it (Debug builds).
	 *  \return True if removeUncountedOwner() kept the object as released, which
	 *    only a Debug build of the library does; always false in other builds.
	 *
	 *  Beagle::UncountedPointerT checks it in Debug builds, so that a tree or a
	 *  program used after its System was destroyed stops the program with a
	 *  message instead of reading freed memory.
	 */
	inline bool isReleasedByOwner() const
	{
		return (mRefCounter.load(std::memory_order_relaxed) & (eUncountedFlag | eOwnerMask)) == (eUncountedFlag | eOwnerMask);
	}

	bool addUncountedOwner();
	bool removeUncountedOwner();

	/*!
	 *  \brief Increments the reference count; called by Beagle::Pointer when it starts to point here.
	 *  \return This object.
	 *
	 *  The increment is atomic with relaxed ordering: a thread can only add a
	 *  reference to an object it already reaches through another reference.
	 */
	inline Object* refer()
	{
#ifndef BEAGLE_NDEBUG
		checkRefer(mRefCounter.fetch_add(1, std::memory_order_relaxed));
#else  // BEAGLE_NDEBUG
		mRefCounter.fetch_add(1, std::memory_order_relaxed);
#endif // BEAGLE_NDEBUG
		return this;
	}

	/*!
	 *  \brief Decrements the reference count and deletes the object when it reaches zero.
	 *
	 *  Called by Beagle::Pointer when it stops pointing here. The decrement is
	 *  atomic with acquire-release ordering, so that the thread that deletes the
	 *  object sees every write made through the other references. The object
	 *  must have been created with \c new.
	 */
	inline void unrefer()
	{
		const unsigned int lOld = mRefCounter.fetch_sub(1, std::memory_order_acq_rel);
#ifndef BEAGLE_NDEBUG
		checkUnrefer(lOld);
#endif // BEAGLE_NDEBUG
		if(lOld == 1) delete this;
	}

private:

	//! Bit of the count word set while the object has at least one owner (isUncounted()).
	static constexpr unsigned int eUncountedFlag = 0x80000000u;
	//! One owner, in the owner field (bits 24 to 30) of an object with the flag set.
	static constexpr unsigned int eOwnerUnit = 0x01000000u;
	//! Owner field: the number of owners, 1 to 127, of an object with the flag set.
	static constexpr unsigned int eOwnerMask = 0x7F000000u;
	//! Counted references of an object with the flag set (bits 0 to 23).
	static constexpr unsigned int eOwnedCountMask = 0x00FFFFFFu;

	void checkNoReferenceAtDestruction() const;
	void checkRefer(unsigned int inOldValue) const;
	void checkUnrefer(unsigned int inOldValue) const;

	//! Number of smart pointers that refer to this object; for an object with owners, also the flag and the owner count (see \ref ObjPt).
	std::atomic<unsigned int> mRefCounter;
};

}


/*!
 *  \brief   Tests whether an object is less than another.
 *  \param   inLeftObj  Left operand.
 *  \param   inRightObj Right operand.
 *  \return  \c inLeftObj.isLess(inRightObj).
 *  \relates Beagle::Object
 */
inline bool operator<(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
	return inLeftObj.isLess(inRightObj);
}


/*!
 *  \brief   Tests whether an object is less than or equal to another.
 *  \param   inLeftObj  Left operand.
 *  \param   inRightObj Right operand.
 *  \return  \c inLeftObj.isLess(inRightObj) or \c inLeftObj.isEqual(inRightObj).
 *  \relates Beagle::Object
 */
inline bool operator<=(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
	return (inLeftObj.isLess(inRightObj) || inLeftObj.isEqual(inRightObj));
}


/*!
 *  \brief   Tests whether an object is greater than another.
 *  \param   inLeftObj  Left operand.
 *  \param   inRightObj Right operand.
 *  \return  \c inRightObj.isLess(inLeftObj).
 *  \relates Beagle::Object
 */
inline bool operator>(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
	return inRightObj.isLess(inLeftObj);
}


/*!
 *  \brief   Tests whether an object is greater than or equal to another.
 *  \param   inLeftObj  Left operand.
 *  \param   inRightObj Right operand.
 *  \return  \c inRightObj.isLess(inLeftObj) or \c inLeftObj.isEqual(inRightObj).
 *  \relates Beagle::Object
 */
inline bool operator>=(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
	return (inRightObj.isLess(inLeftObj) || inLeftObj.isEqual(inRightObj));
}


/*!
 *  \brief   Tests whether two objects are equal.
 *  \param   inLeftObj  Left operand.
 *  \param   inRightObj Right operand.
 *  \return  \c inLeftObj.isEqual(inRightObj).
 *  \relates Beagle::Object
 */
inline bool operator==(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
	return inLeftObj.isEqual(inRightObj);
}


/*!
 *  \brief   Tests whether two objects differ.
 *  \param   inLeftObj  Left operand.
 *  \param   inRightObj Right operand.
 *  \return  The negation of \c inLeftObj.isEqual(inRightObj).
 *  \relates Beagle::Object
 */
inline bool operator!=(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
	return (inLeftObj.isEqual(inRightObj) == false);
}


#endif // Beagle_Core_Object_hpp
