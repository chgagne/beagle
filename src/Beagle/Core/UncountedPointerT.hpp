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
 *  \file   Beagle/Core/UncountedPointerT.hpp
 *  \brief  Definition of the class template UncountedPointerT and of the class UncountedOwner.
 *
 *  Declares Beagle::UncountedPointerT, a handle that does not count its reference
 *  to an object marked by an owner, and Beagle::UncountedOwner, the list of the
 *  objects an owner marked. See \ref ObjPt, Objects with uncounted references.
 */

#ifndef Beagle_Core_UncountedPointerT_hpp
#define Beagle_Core_UncountedPointerT_hpp

#include <cstdio>
#include <cstdlib>
#include <unordered_set>
#include <utility>
#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/AssertException.hpp"


namespace Beagle
{

/*!
 *  \class UncountedPointerT Beagle/Core/UncountedPointerT.hpp "Beagle/Core/UncountedPointerT.hpp"
 *  \brief Handle that leaves its reference out of the count of an object marked
 *    by an owner, and counts it otherwise.
 *  \tparam T Class pointed to, a subclass of Beagle::Object.
 *  \tparam HandleType Ordinary handle type of \p T (\c T::Handle), to and from
 *    which this handle converts.
 *  \ingroup Core
 *  \ingroup ObjPt
 *
 *  Used where one object is held by a very large number of handles in every
 *  thread: the primitive of a Beagle::GP::Node (GP trees) and the elements of a
 *  Beagle::LinGP::Program. When the object is marked (Beagle::Object::isUncounted(),
 *  set by its owner with Beagle::Object::addUncountedOwner()), the handle stores
 *  the plain pointer and neither copying nor destroying it writes the object's
 *  count: it only reads the mark. When the object is not marked (an ephemeral
 *  constant made for one node, an ADF invoker, a primitive inserted after the
 *  owner marked the set), the handle counts as a Beagle::Pointer does.
 *
 *  \par Interface
 *  The handle reads like a \c T::Handle: `->`, `*`, getPointer(), the
 *  comparisons, `!`. It converts implicitly to a \p HandleType, which makes an
 *  ordinary, counted copy (`T::Handle lCopy = lNode.mPrimitive;`, a call to a
 *  function taking `const T::Handle&`, castHandleT() into a copy), and it is
 *  assigned from a \p HandleType or a plain pointer. It does not derive from
 *  \p HandleType, so that a reference to a plain handle cannot be bound to it: so code cannot assign, swap or move it
 *  through the base type, which would unbalance the count of a marked object.
 *  Moving it into another UncountedPointerT moves the reference as it is;
 *  "moving" it into a plain handle makes a counted copy and leaves it unchanged.
 *
 *  \par Contract
 *  Whether a reference is counted is decided from the mark, when the handle
 *  takes the object and again when it lets it go. The owner must keep its mark
 *  while handles of this type hold the object: trees and programs must be
 *  destroyed before the System that owns their primitives or instructions
 *  (Beagle::System::getUncountedOwner()). In a Debug build, the System keeps
 *  the objects it released allocated and marked (Beagle::Object::isReleasedByOwner()),
 *  and a handle of this type that dereferences, copies or destroys such an
 *  object while no ordinary handle holds it (the objects that a Release build
 *  deletes) stops the program with the message "used, copied or destroyed
 *  after the System ... was destroyed"; while ordinary handles hold it, the
 *  handle counts and releases its reference as they do (it was counted when
 *  taken before the System marked the object, as in a tree built before the
 *  System's initialization). A Release build frees the unheld objects, and
 *  such a use reads freed memory.
 *  A reference returned by castHandleT() on the converted copy lives only
 *  until the end of the expression: copy it into a handle.
 *
 *  \par Layout
 *  One plain pointer, like Beagle::Pointer: a Beagle::GP::Node stays 16 bytes.
 *
 *  \par Threading
 *  As for Beagle::Pointer: a handle variable must not be written by one thread
 *  while another reads it. The mark is read with relaxed ordering; it changes
 *  only outside parallel regions.
 *
 *  \sa Beagle::Object, Beagle::Pointer, Beagle::UncountedOwner
 */
template <class T, class HandleType>
class UncountedPointerT
{

public:

	//! Constructs a NULL handle.
	inline UncountedPointerT() noexcept :
		mObject(NULL)
	{ }

	/*!
	 *  \brief Constructs a handle to an object.
	 *  \param inObjPtr Object pointed to, or NULL; counted unless it is marked.
	 */
	inline UncountedPointerT(const T* inObjPtr) :
		mObject(NULL)
	{
		acquire(inObjPtr);
	}

	/*!
	 *  \brief Constructs a handle to the object of an ordinary handle.
	 *  \param inPointer Handle copied; its object is counted unless it is marked.
	 */
	inline UncountedPointerT(const HandleType& inPointer) :
		mObject(NULL)
	{
		acquire(inPointer.getPointer());
	}

	/*!
	 *  \brief Constructs a copy of a handle.
	 *  \param inPointer Handle copied; its object is counted unless it is marked.
	 */
	inline UncountedPointerT(const UncountedPointerT& inPointer) :
		mObject(NULL)
	{
		acquire(inPointer.mObject);
	}

	/*!
	 *  \brief Constructs a handle by taking over the object of another one.
	 *  \param ioPointer Handle emptied; its reference, counted or not, is moved as it is.
	 */
	inline UncountedPointerT(UncountedPointerT&& ioPointer) noexcept :
		mObject(ioPointer.mObject)
	{
		ioPointer.mObject = NULL;
	}

	//! Releases the reference: nothing for a marked object, Beagle::Object::unrefer() otherwise.
	inline ~UncountedPointerT()
	{
		release(mObject);
	}

	/*!
	 *  \brief Points to another object.
	 *  \param inObjPtr New object, or NULL.
	 *  \return This handle.
	 */
	inline UncountedPointerT& operator=(const T* inObjPtr)
	{
		replace(inObjPtr);
		return *this;
	}

	/*!
	 *  \brief Points to the object of an ordinary handle.
	 *  \param inPointer Handle whose object is taken.
	 *  \return This handle.
	 */
	inline UncountedPointerT& operator=(const HandleType& inPointer)
	{
		replace(inPointer.getPointer());
		return *this;
	}

	/*!
	 *  \brief Points to the object of another handle.
	 *  \param inPointer Handle whose object is taken.
	 *  \return This handle.
	 */
	inline UncountedPointerT& operator=(const UncountedPointerT& inPointer)
	{
		replace(inPointer.mObject);
		return *this;
	}

	/*!
	 *  \brief Takes over the object of another handle.
	 *  \param ioPointer Handle emptied; its reference, counted or not, is moved as it is.
	 *  \return This handle.
	 */
	inline UncountedPointerT& operator=(UncountedPointerT&& ioPointer) noexcept
	{
		if(this == &ioPointer) return *this;
		T* lOld = mObject;
		mObject = ioPointer.mObject;
		ioPointer.mObject = NULL;
		release(lOld);
		return *this;
	}

	/*!
	 *  \brief Makes an ordinary, counted handle to the object.
	 *  \return A \p HandleType to the object, or NULL.
	 */
	inline operator HandleType() const
	{
		return HandleType(get());
	}

	/*!
	 *  \brief Returns the object.
	 *  \return Reference to the object.
	 *  \throw Beagle::AssertException If the handle is NULL (Debug builds).
	 */
	inline T& operator*()
	{
		Beagle_NonNullPointerAssertM(mObject);
		return *get();
	}

	/*!
	 *  \brief Returns the object (const version).
	 *  \return Constant reference to the object.
	 *  \throw Beagle::AssertException If the handle is NULL (Debug builds).
	 */
	inline const T& operator*() const
	{
		Beagle_NonNullPointerAssertM(mObject);
		return *get();
	}

	/*!
	 *  \brief Gives access to the members of the object.
	 *  \return Plain pointer to the object.
	 *  \throw Beagle::AssertException If the handle is NULL (Debug builds).
	 */
	inline T* operator->()
	{
		Beagle_NonNullPointerAssertM(mObject);
		return get();
	}

	/*!
	 *  \brief Gives access to the members of the object (const version).
	 *  \return Constant plain pointer to the object.
	 *  \throw Beagle::AssertException If the handle is NULL (Debug builds).
	 */
	inline const T* operator->() const
	{
		Beagle_NonNullPointerAssertM(mObject);
		return get();
	}

	/*!
	 *  \brief Returns the plain pointer to the object, without changing any count.
	 *  \return Plain pointer, or NULL.
	 */
	inline T* getPointer()
	{
		return get();
	}

	/*!
	 *  \brief Returns the plain pointer to the object (const version).
	 *  \return Constant plain pointer, or NULL.
	 */
	inline const T* getPointer() const
	{
		return get();
	}

	/*!
	 *  \brief Tests whether the handle is NULL.
	 *  \return True for a NULL handle.
	 */
	inline bool operator!() const
	{
		return mObject == NULL;
	}

	/*!
	 *  \brief Tests whether the handle points to an object.
	 *  \param inObjPtr Plain pointer compared; NULL tests for a NULL handle.
	 *  \return True if the handle points to \p inObjPtr.
	 */
	inline bool operator==(const Object* inObjPtr) const
	{
		return static_cast<const Object*>(mObject) == inObjPtr;
	}

	/*!
	 *  \brief Tests whether the handle points elsewhere than an object.
	 *  \param inObjPtr Plain pointer compared.
	 *  \return The negation of operator==(const Object*).
	 */
	inline bool operator!=(const Object* inObjPtr) const
	{
		return static_cast<const Object*>(mObject) != inObjPtr;
	}

	/*!
	 *  \brief Tests whether two handles point to the same object.
	 *  \param inPointer Handle compared.
	 *  \return True if both point to the same object (or are NULL).
	 */
	inline bool operator==(const UncountedPointerT& inPointer) const
	{
		return mObject == inPointer.mObject;
	}

	/*!
	 *  \brief Tests whether two handles point to different objects.
	 *  \param inPointer Handle compared.
	 *  \return The negation of operator==(const UncountedPointerT&).
	 */
	inline bool operator!=(const UncountedPointerT& inPointer) const
	{
		return mObject != inPointer.mObject;
	}

	/*!
	 *  \brief Tests whether this handle and a plain pointer point to the same object.
	 *  \param inPointer Ordinary pointer compared.
	 *  \return True if both point to the same object (or are NULL).
	 */
	inline bool operator==(const Pointer& inPointer) const
	{
		return static_cast<const Object*>(mObject) == inPointer.getPointer();
	}

	/*!
	 *  \brief Tests whether this handle and a plain pointer point to different objects.
	 *  \param inPointer Ordinary pointer compared.
	 *  \return The negation of operator==(const Pointer&).
	 */
	inline bool operator!=(const Pointer& inPointer) const
	{
		return static_cast<const Object*>(mObject) != inPointer.getPointer();
	}

	/*!
	 *  \brief Exchanges the objects of two handles of this type, without changing any count.
	 *  \param ioOther Handle that receives this handle's object and gives its own.
	 */
	inline void swap(UncountedPointerT& ioOther) noexcept
	{
		std::swap(mObject, ioOther.mObject);
	}

private:

	/*!
	 *  \brief Returns the object, checking in Debug builds that its owner did not release it.
	 *  \return The plain pointer, or NULL.
	 */
	inline T* get() const
	{
#ifndef BEAGLE_NDEBUG
		if((mObject != NULL) && mObject->isReleasedByOwner() && (mObject->getRefCounter() == 0)) abortReleased();
#endif // BEAGLE_NDEBUG
		return mObject;
	}

	/*!
	 *  \brief Starts to point to an object; the handle must be NULL.
	 *  \param inObjPtr Object, or NULL; counted (Beagle::Object::refer()) unless it is marked.
	 */
	inline void acquire(const T* inObjPtr)
	{
		if(inObjPtr == NULL) return;
		T* lObject = const_cast<T*>(inObjPtr);
#ifndef BEAGLE_NDEBUG
		if(lObject->isReleasedByOwner()) {
			// Released by its System (Debug builds keep it): valid only while
			// ordinary handles hold it, and then counted as they are.
			if(lObject->getRefCounter() == 0) abortReleased();
			lObject->refer();
			mObject = lObject;
			return;
		}
#endif // BEAGLE_NDEBUG
		if(!lObject->isUncounted()) lObject->refer();
		mObject = lObject;
	}

	/*!
	 *  \brief Lets go of an object this handle no longer points to.
	 *  \param inObject Object, or NULL; Beagle::Object::unrefer() is called unless it is marked.
	 */
	static inline void release(T* inObject)
	{
		if(inObject == NULL) return;
#ifndef BEAGLE_NDEBUG
		if(inObject->isReleasedByOwner()) {
			// A Release build deletes an object released with no counted handle
			// left; with counted handles, the reference is one of them.
			if(inObject->getRefCounter() == 0) abortReleased();
			inObject->unrefer();
			return;
		}
#endif // BEAGLE_NDEBUG
		if(!inObject->isUncounted()) inObject->unrefer();
	}

	/*!
	 *  \brief Points to another object, taking it before releasing the previous one.
	 *  \param inObjPtr New object, or NULL.
	 */
	inline void replace(const T* inObjPtr)
	{
		T* lOld = mObject;
		if(lOld == inObjPtr) return;
		mObject = NULL;
		acquire(inObjPtr);
		release(lOld);
	}

	/*!
	 *  \brief Stops the program: the object was released by its owner (Debug builds).
	 *
	 *  An exception could not leave the destructors and parallel regions where
	 *  this is detected, so the message is printed and the program aborts.
	 */
	[[noreturn]] static void abortReleased()
	{
		std::fprintf(stderr,
		             "Open BEAGLE: a GP tree or a LinGP program was used, copied or destroyed after "
		             "the System that owns its primitives or instructions was destroyed. Trees, "
		             "programs and the individuals holding them must not outlive their System "
		             "(see Beagle::UncountedPointerT).\n");
		std::abort();
	}

	T* mObject; //!< Object pointed to, or NULL; counted unless it is marked (see the class description).
};


/*!
 *  \class UncountedOwner Beagle/Core/UncountedPointerT.hpp "Beagle/Core/UncountedPointerT.hpp"
 *  \brief The objects an owner marked as having uncounted references; releases
 *    them when it is destroyed.
 *  \ingroup Core
 *  \ingroup ObjPt
 *
 *  Each Beagle::System has one (Beagle::System::getUncountedOwner()), into which
 *  Beagle::GP::PrimitiveSuperSet records the primitives of its sets and
 *  Beagle::LinGP::InstructionSuperSet the instructions of its sets. own() marks
 *  an object (Beagle::Object::addUncountedOwner()) once and records it; the
 *  record outlives the sets, so that the primitives of a set that was replaced
 *  or cleared stay alive for the trees that still hold them. releaseAll(),
 *  called by the System's destructor after its components are released, and
 *  by the owner's own destructor, removes each mark
 *  (Beagle::Object::removeUncountedOwner()) and deletes the objects that no
 *  counted handle holds; the others are deleted by their last counted handle.
 *  A Debug build keeps them allocated and marked as released instead (see
 *  Beagle::UncountedPointerT, Contract).
 *
 *  \par Copies
 *  A copy owns the same objects: it marks each of them once more, so that the
 *  objects stay alive until both the original and the copy are destroyed (a
 *  copied System shares the components, and so the trees, of the original).
 *  Assignment releases the target's objects and then owns those of the source.
 *
 *  \par Threading
 *  own(), copies and releaseAll() are called outside parallel regions. Owners
 *  of different Systems may run in different threads: the marks are atomic.
 *
 *  \sa Beagle::UncountedPointerT, Beagle::Object
 */
class UncountedOwner
{

public:

	//! Constructs an owner of nothing.
	UncountedOwner()
	{ }

	/*!
	 *  \brief Constructs an owner of the same objects as another one.
	 *  \param inOriginal Owner whose objects are marked once more and recorded.
	 */
	UncountedOwner(const UncountedOwner& inOriginal)
	{
		for(std::size_t i = 0; i < inOriginal.mObjects.size(); ++i) own(inOriginal.mObjects[i]);
	}

	/*!
	 *  \brief Releases the objects of this owner, then owns those of another one.
	 *  \param inOriginal Owner whose objects are marked once more and recorded.
	 *  \return This owner.
	 */
	UncountedOwner& operator=(const UncountedOwner& inOriginal)
	{
		if(this == &inOriginal) return *this;
		const std::vector<Object*> lObjects = inOriginal.mObjects;
		releaseAll();
		for(std::size_t i = 0; i < lObjects.size(); ++i) own(lObjects[i]);
		return *this;
	}

	//! Removes the marks of every object owned, deleting those no counted handle holds.
	~UncountedOwner()
	{
		releaseAll();
	}

	/*!
	 *  \brief Marks an object, once, and records it.
	 *  \param ioObject Object to own; NULL is ignored.
	 *  \return True if the object is owned by this owner (now or before); false if
	 *    Beagle::Object::addUncountedOwner() declined, and the object stays counted.
	 */
	bool own(Object* ioObject)
	{
		if(ioObject == NULL) return false;
		if(mSet.find(ioObject) != mSet.end()) return true;
		if(!ioObject->addUncountedOwner()) return false;
		mSet.insert(ioObject);
		mObjects.push_back(ioObject);
		return true;
	}

	/*!
	 *  \brief Tells whether this owner marked an object.
	 *  \param inObject Object looked up.
	 *  \return True if own() recorded it.
	 */
	bool owns(const Object* inObject) const
	{
		return mSet.find(const_cast<Object*>(inObject)) != mSet.end();
	}

	/*!
	 *  \brief Returns the number of objects owned.
	 *  \return Number of objects recorded by own().
	 */
	std::size_t size() const
	{
		return mObjects.size();
	}

	/*!
	 *  \brief Removes the marks of every object owned, deleting those no counted handle holds.
	 *
	 *  The handles of type Beagle::UncountedPointerT that hold these objects must
	 *  already be destroyed. The objects are released in the reverse order of
	 *  own(): an object owned later may hold an uncounted handle to one owned
	 *  earlier (a primitive built from another), whose mark must still be there
	 *  when the later one is deleted. The library's owned objects (GP primitives,
	 *  LinGP instructions) hold no such handle. Called by the destructor and by
	 *  Beagle::System's destructor.
	 */
	void releaseAll()
	{
		for(std::size_t i = mObjects.size(); i > 0; --i) {
			if(mObjects[i - 1]->removeUncountedOwner()) delete mObjects[i - 1];
		}
		mObjects.clear();
		mSet.clear();
	}

private:

	std::vector<Object*>        mObjects; //!< Objects marked by this owner, in marking order.
	std::unordered_set<Object*> mSet;     //!< The same objects, for the test in own().
};

}

#endif // Beagle_Core_UncountedPointerT_hpp
