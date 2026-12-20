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

#include <unordered_set>
#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"


namespace Beagle
{

/*!
 *  \class UncountedPointerT Beagle/Core/UncountedPointerT.hpp "Beagle/Core/UncountedPointerT.hpp"
 *  \brief Handle that leaves its reference out of the count of an object marked
 *    by an owner, and counts it otherwise.
 *  \tparam T Class pointed to, a subclass of Beagle::Object.
 *  \tparam BaseType Handle type of \p T (\c T::Handle), from which this handle
 *    derives, so that it can be used wherever a \c T::Handle is read.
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
 *  \par Contract
 *  Whether a reference is counted is decided from the mark, when the handle
 *  takes the object and again when it lets it go. So:
 *  - the owner must keep its mark while handles of this type hold the object:
 *    trees and programs must be destroyed before the System that owns their
 *    primitives or instructions (Beagle::System::getUncountedOwner());
 *  - a handle of this type must be changed only through its own members. Code
 *    that changes it through a reference to its base type (assignment, swap, or
 *    castHandleT() followed by an assignment) unbalances the count of a marked
 *    object. Reading it through the base type (copying it into a \c T::Handle,
 *    calling its members) is safe: that copy counts and releases its own
 *    reference.
 *
 *  \par Threading
 *  As for Beagle::Pointer: a handle variable must not be written by one thread
 *  while another reads it. The mark is read with relaxed ordering; it changes
 *  only outside parallel regions.
 *
 *  \sa Beagle::Object, Beagle::Pointer, Beagle::UncountedOwner
 */
template <class T, class BaseType>
class UncountedPointerT : public BaseType
{

public:

	//! Constructs a NULL handle.
	inline UncountedPointerT() noexcept :
		BaseType()
	{ }

	/*!
	 *  \brief Constructs a handle to an object.
	 *  \param inObjPtr Object pointed to, or NULL; counted unless it is marked.
	 */
	inline UncountedPointerT(const T* inObjPtr) :
		BaseType()
	{
		acquire(inObjPtr);
	}

	/*!
	 *  \brief Constructs a handle to the object of a handle of the base type.
	 *  \param inPointer Handle copied; its object is counted unless it is marked.
	 */
	inline UncountedPointerT(const BaseType& inPointer) :
		BaseType()
	{
		acquire(inPointer.getPointer());
	}

	/*!
	 *  \brief Constructs a copy of a handle.
	 *  \param inPointer Handle copied; its object is counted unless it is marked.
	 */
	inline UncountedPointerT(const UncountedPointerT& inPointer) :
		BaseType()
	{
		acquire(inPointer.getPointer());
	}

	/*!
	 *  \brief Constructs a handle by taking over the object of another one.
	 *  \param ioPointer Handle emptied; its reference, counted or not, is moved as it is.
	 */
	inline UncountedPointerT(UncountedPointerT&& ioPointer) noexcept :
		BaseType()
	{
		this->assignUncounted(const_cast<T*>(ioPointer.getPointer()));
		ioPointer.assignUncounted(NULL);
	}

	//! Releases the reference: nothing for a marked object, Beagle::Object::unrefer() otherwise.
	inline ~UncountedPointerT()
	{
		release(const_cast<T*>(this->getPointer()));
		this->assignUncounted(NULL);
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
	 *  \brief Points to the object of a handle of the base type.
	 *  \param inPointer Handle whose object is taken.
	 *  \return This handle.
	 */
	inline UncountedPointerT& operator=(const BaseType& inPointer)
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
		replace(inPointer.getPointer());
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
		T* lOld = const_cast<T*>(this->getPointer());
		this->assignUncounted(const_cast<T*>(ioPointer.getPointer()));
		ioPointer.assignUncounted(NULL);
		release(lOld);
		return *this;
	}

	/*!
	 *  \brief Exchanges the objects of two handles of this type, without changing any count.
	 *  \param ioOther Handle that receives this handle's object and gives its own.
	 */
	inline void swap(UncountedPointerT& ioOther) noexcept
	{
		BaseType::swap(ioOther);
	}

private:

	/*!
	 *  \brief Starts to point to an object; the handle must be NULL.
	 *  \param inObjPtr Object, or NULL; counted (Beagle::Object::refer()) unless it is marked.
	 */
	inline void acquire(const T* inObjPtr)
	{
		if(inObjPtr == NULL) return;
		T* lObject = const_cast<T*>(inObjPtr);
		if(!lObject->isUncounted()) lObject->refer();
		this->assignUncounted(lObject);
	}

	/*!
	 *  \brief Lets go of an object this handle no longer points to.
	 *  \param inObject Object, or NULL; Beagle::Object::unrefer() is called unless it is marked.
	 */
	static inline void release(T* inObject)
	{
		if((inObject != NULL) && !inObject->isUncounted()) inObject->unrefer();
	}

	/*!
	 *  \brief Points to another object, taking it before releasing the previous one.
	 *  \param inObjPtr New object, or NULL.
	 */
	inline void replace(const T* inObjPtr)
	{
		T* lOld = const_cast<T*>(this->getPointer());
		if(lOld == inObjPtr) return;
		T* lNew = const_cast<T*>(inObjPtr);
		if((lNew != NULL) && !lNew->isUncounted()) lNew->refer();
		this->assignUncounted(lNew);
		release(lOld);
	}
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
 *
 *  \par Copies
 *  A copy starts empty, and assignment keeps the target's list: the marks
 *  belong to the owner that made them.
 *
 *  \par Threading
 *  own() and the destructor are called outside parallel regions. Owners of
 *  different Systems may run in different threads: the marks are atomic.
 *
 *  \sa Beagle::UncountedPointerT, Beagle::Object
 */
class UncountedOwner
{

public:

	//! Constructs an owner of nothing.
	UncountedOwner()
	{ }

	//! Constructs an owner of nothing (the marks of \p inOriginal stay with it).
	UncountedOwner(const UncountedOwner& /*inOriginal*/)
	{ }

	/*!
	 *  \brief Keeps the objects of this owner (the marks of \p inOriginal stay with it).
	 *  \return This owner.
	 */
	UncountedOwner& operator=(const UncountedOwner& /*inOriginal*/)
	{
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
	 *  already be destroyed. Called by the destructor.
	 */
	void releaseAll()
	{
		for(std::size_t i = 0; i < mObjects.size(); ++i) {
			if(mObjects[i]->removeUncountedOwner()) delete mObjects[i];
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
