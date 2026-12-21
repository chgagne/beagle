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

#include <cstdint>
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
#include "Beagle/Core/castObjectT.hpp"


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
 *  Beagle::LinGP::Program. When it takes an object that is marked
 *  (Beagle::Object::isUncounted(), set by its owner with
 *  Beagle::Object::addUncountedOwner()), the handle stores the plain pointer and
 *  does not count it: copying it only reads the mark, and destroying it reads
 *  nothing. When the object is not marked (an ephemeral constant made for one
 *  node, an ADF invoker, a primitive inserted after the owner marked the set),
 *  the handle counts its reference as a Beagle::Pointer does.
 *
 *  \par Layout
 *  One word, like Beagle::Pointer, so that a Beagle::GP::Node stays 16 bytes:
 *  the pointer to the object, with bit 0 set when this handle counted its
 *  reference (objects are aligned on at least 8 bytes). Each handle therefore
 *  knows whether it must give its reference back, whatever happens to the
 *  object's mark afterwards: a handle that counted releases its count, one that
 *  did not releases nothing.
 *
 *  \par Interface
 *  The handle reads like a \c T::Handle: `->`, `*`, getPointer(), the
 *  comparisons, `!`. It converts implicitly to a \p HandleType, which makes an
 *  ordinary, counted copy (`T::Handle lCopy = lNode.mPrimitive;`, a call to a
 *  function taking `const T::Handle&`), and it is assigned from a
 *  \p HandleType or a plain pointer. castHandleT() on it returns a counted
 *  handle by value (Beagle::castHandleT(const UncountedPointerT<T, HandleType>&)),
 *  so that binding the result to a const reference extends its life. It does not
 *  derive from \p HandleType, so that a reference to a plain handle cannot be
 *  bound to it: code cannot assign, swap or move it through the base type,
 *  which would unbalance the count of a marked object. Moving it into another
 *  UncountedPointerT moves the reference as it is; "moving" it into a plain
 *  handle makes a counted copy and leaves it unchanged.
 *
 *  \par Contract
 *  An uncounted reference is valid only while the owner keeps its mark: trees
 *  and programs must not outlive the System that owns their primitives or
 *  instructions (Beagle::System::getUncountedOwner()). A Release build deletes
 *  the released objects that no counted reference holds, and a tree used after
 *  its System then reads freed memory (destroying it reads nothing). In a Debug
 *  build, the System keeps every object it releases allocated and marked
 *  (Beagle::Object::isReleasedByOwner()), and a handle that did not count its
 *  reference and dereferences, converts, copies or destroys such an object
 *  stops the program with the message "used, copied or destroyed after the
 *  System ... was destroyed", whether or not other handles (a primitive set kept
 *  by the program) still hold the object. Handles that counted their reference
 *  (taken before the System marked the object) stay valid.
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
		mWord(0)
	{ }

	/*!
	 *  \brief Constructs a handle to an object.
	 *  \param inObjPtr Object pointed to, or NULL; counted unless it is marked.
	 */
	inline UncountedPointerT(const T* inObjPtr) :
		mWord(take(inObjPtr))
	{ }

	/*!
	 *  \brief Constructs a handle to the object of an ordinary handle.
	 *  \param inPointer Handle copied; its object is counted unless it is marked.
	 */
	inline UncountedPointerT(const HandleType& inPointer) :
		mWord(take(inPointer.getPointer()))
	{ }

	/*!
	 *  \brief Constructs a copy of a handle.
	 *  \param inPointer Handle copied; its object is counted unless it is marked.
	 */
	inline UncountedPointerT(const UncountedPointerT& inPointer) :
		mWord(take(inPointer.get()))
	{ }

	/*!
	 *  \brief Constructs a handle by taking over the object of another one.
	 *  \param ioPointer Handle emptied; its reference, counted or not, is moved as it is.
	 */
	inline UncountedPointerT(UncountedPointerT&& ioPointer) noexcept :
		mWord(ioPointer.mWord)
	{
		ioPointer.mWord = 0;
	}

	//! Releases the reference: Beagle::Object::unrefer() if this handle counted it, nothing otherwise.
	inline ~UncountedPointerT()
	{
		drop(mWord);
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
		if(this != &inPointer) replace(inPointer.get());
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
		const std::uintptr_t lOld = mWord;
		mWord = ioPointer.mWord;
		ioPointer.mWord = 0;
		drop(lOld);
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
		Beagle_NonNullPointerAssertM(object(mWord));
		return *get();
	}

	/*!
	 *  \brief Returns the object (const version).
	 *  \return Constant reference to the object.
	 *  \throw Beagle::AssertException If the handle is NULL (Debug builds).
	 */
	inline const T& operator*() const
	{
		Beagle_NonNullPointerAssertM(object(mWord));
		return *get();
	}

	/*!
	 *  \brief Gives access to the members of the object.
	 *  \return Plain pointer to the object.
	 *  \throw Beagle::AssertException If the handle is NULL (Debug builds).
	 */
	inline T* operator->()
	{
		Beagle_NonNullPointerAssertM(object(mWord));
		return get();
	}

	/*!
	 *  \brief Gives access to the members of the object (const version).
	 *  \return Constant plain pointer to the object.
	 *  \throw Beagle::AssertException If the handle is NULL (Debug builds).
	 */
	inline const T* operator->() const
	{
		Beagle_NonNullPointerAssertM(object(mWord));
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
		return mWord == 0;
	}

	/*!
	 *  \brief Tests whether the handle points to an object.
	 *  \param inObjPtr Plain pointer compared; NULL tests for a NULL handle.
	 *  \return True if the handle points to \p inObjPtr.
	 */
	inline bool operator==(const Object* inObjPtr) const
	{
		return static_cast<const Object*>(object(mWord)) == inObjPtr;
	}

	/*!
	 *  \brief Tests whether the handle points elsewhere than an object.
	 *  \param inObjPtr Plain pointer compared.
	 *  \return The negation of operator==(const Object*).
	 */
	inline bool operator!=(const Object* inObjPtr) const
	{
		return static_cast<const Object*>(object(mWord)) != inObjPtr;
	}

	/*!
	 *  \brief Tests whether two handles point to the same object.
	 *  \param inPointer Handle compared.
	 *  \return True if both point to the same object (or are NULL).
	 */
	inline bool operator==(const UncountedPointerT& inPointer) const
	{
		return object(mWord) == object(inPointer.mWord);
	}

	/*!
	 *  \brief Tests whether two handles point to different objects.
	 *  \param inPointer Handle compared.
	 *  \return The negation of operator==(const UncountedPointerT&).
	 */
	inline bool operator!=(const UncountedPointerT& inPointer) const
	{
		return object(mWord) != object(inPointer.mWord);
	}

	/*!
	 *  \brief Tests whether this handle and an ordinary pointer point to the same object.
	 *  \param inPointer Ordinary pointer compared.
	 *  \return True if both point to the same object (or are NULL).
	 */
	inline bool operator==(const Pointer& inPointer) const
	{
		return static_cast<const Object*>(object(mWord)) == inPointer.getPointer();
	}

	/*!
	 *  \brief Tests whether this handle and an ordinary pointer point to different objects.
	 *  \param inPointer Ordinary pointer compared.
	 *  \return The negation of operator==(const Pointer&).
	 */
	inline bool operator!=(const Pointer& inPointer) const
	{
		return static_cast<const Object*>(object(mWord)) != inPointer.getPointer();
	}

	/*!
	 *  \brief Exchanges the objects of two handles of this type, without changing any count.
	 *  \param ioOther Handle that receives this handle's object and gives its own.
	 */
	inline void swap(UncountedPointerT& ioOther) noexcept
	{
		std::swap(mWord, ioOther.mWord);
	}

private:

	//! Bit 0 of mWord: this handle counted its reference.
	static constexpr std::uintptr_t eCounted = 1;

	/*!
	 *  \brief Returns the object of a word.
	 *  \param inWord Word of a handle.
	 *  \return The plain pointer, without the counted bit.
	 */
	static inline T* object(std::uintptr_t inWord)
	{
		return reinterpret_cast<T*>(inWord & ~eCounted);
	}

	/*!
	 *  \brief Returns the object, checking in Debug builds that an uncounted
	 *    reference was not released by its owner.
	 *  \return The plain pointer, or NULL.
	 */
	inline T* get() const
	{
		T* lObject = object(mWord);
#ifndef BEAGLE_NDEBUG
		if((lObject != NULL) && ((mWord & eCounted) == 0) && lObject->isReleasedByOwner()) abortReleased();
#endif // BEAGLE_NDEBUG
		return lObject;
	}

	/*!
	 *  \brief Takes a reference to an object and returns the word that records it.
	 *  \param inObjPtr Object, or NULL.
	 *  \return 0 for NULL; the pointer for a marked object (not counted); the
	 *    pointer with the counted bit after Beagle::Object::refer() otherwise.
	 */
	static inline std::uintptr_t take(const T* inObjPtr)
	{
		if(inObjPtr == NULL) return 0;
		T* lObject = const_cast<T*>(inObjPtr);
		if(lObject->isUncounted()) {
#ifndef BEAGLE_NDEBUG
			// Released by its System and kept by a Debug build: a Release build has
			// freed it unless counted handles hold it; count this one as they are.
			if(lObject->isReleasedByOwner()) {
				if(lObject->getRefCounter() == 0) abortReleased();
				lObject->refer();
				return reinterpret_cast<std::uintptr_t>(lObject) | eCounted;
			}
#endif // BEAGLE_NDEBUG
			return reinterpret_cast<std::uintptr_t>(lObject);
		}
		lObject->refer();
		return reinterpret_cast<std::uintptr_t>(lObject) | eCounted;
	}

	/*!
	 *  \brief Gives back the reference recorded in a word.
	 *  \param inWord Word of a handle that no longer holds it.
	 */
	static inline void drop(std::uintptr_t inWord)
	{
		if((inWord & eCounted) != 0) {
			object(inWord)->unrefer();
			return;
		}
#ifndef BEAGLE_NDEBUG
		if((inWord != 0) && object(inWord)->isReleasedByOwner()) abortReleased();
#endif // BEAGLE_NDEBUG
	}

	/*!
	 *  \brief Points to another object, taking it before releasing the previous one.
	 *  \param inObjPtr New object, or NULL.
	 */
	inline void replace(const T* inObjPtr)
	{
		if(object(mWord) == inObjPtr) return;
		const std::uintptr_t lOld = mWord;
		mWord = take(inObjPtr);
		drop(lOld);
	}

	/*!
	 *  \brief Stops the program: an uncounted reference outlived its owner (Debug builds).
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

	std::uintptr_t mWord; //!< Pointer to the object (or 0), with bit 0 set if this handle counted its reference.
};


/*!
 *  \brief Casts the object of an UncountedPointerT to a derived type, into a counted handle.
 *  \tparam CastType Type cast to (\c CastType::Handle is returned).
 *  \tparam T Type of the handle's object.
 *  \tparam HandleType Ordinary handle type of \p T.
 *  \param inPointer Handle cast.
 *  \return A counted \c CastType::Handle to the object, by value, so that a
 *    const reference bound to the result keeps it alive (4.0 code such as
 *    `const Primitive::Handle& h = castHandleT<Primitive>(lNode.mPrimitive);`).
 *  \throw Beagle::BadCastException In a Debug build, if the object is not a
 *    \p CastType (as Beagle::castHandleT()).
 *  \relates Beagle::UncountedPointerT
 */
template <class CastType, class T, class HandleType>
inline typename CastType::Handle castHandleT(const UncountedPointerT<T, HandleType>& inPointer)
{
	const HandleType lCounted = inPointer;
	return castHandleT<CastType>(lCounted);
}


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
