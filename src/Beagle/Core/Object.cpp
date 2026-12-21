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
 *  \file   Beagle/Core/Object.cpp
 *  \brief  Source code of class Object.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <mutex>
#include <sstream>
#include <vector>

using namespace Beagle;


#ifndef BEAGLE_NDEBUG
namespace
{

/*!
 *  \brief Keeps a released object reachable (Debug builds).
 *  \param inObject Object that its last owner released and that a Debug build
 *    never frees (see Object::removeUncountedOwner()).
 *
 *  The objects are recorded in a list that is never freed, so that leak checkers
 *  (LeakSanitizer, valgrind) see them as reachable instead of leaked.
 */
void keepReleasedObject(Object* inObject)
{
	static std::mutex*           sMutex = new std::mutex;
	static std::vector<Object*>* sObjects = new std::vector<Object*>;
	std::lock_guard<std::mutex>  lLock(*sMutex);
	sObjects->push_back(inObject);
}

} // namespace
#endif // BEAGLE_NDEBUG


/*!
 *  \brief Throws if a pointer still refers to the object being destroyed.
 *  \throw Beagle::InternalException If the reference count is not 0, or if the
 *    object still has an owner (see addUncountedOwner()).
 *
 *  Called by the destructor in Debug builds only (BEAGLE_NDEBUG not defined).
 *  It is defined in every build, so that a Debug program can use a Release
 *  library. The throw passes through the destructor, which is implicitly
 *  \c noexcept: the program ends with std::terminate, as in 4.0.0.
 */
void Object::checkNoReferenceAtDestruction() const
{
	Beagle_StackTraceBeginM();
	const unsigned int lValue = mRefCounter.load();
	if((lValue & (eUncountedFlag | eOwnerMask)) == (eUncountedFlag | eOwnerMask)) {
		// Released by its owner in a Debug build (removeUncountedOwner()): kept
		// allocated on purpose; deleting it now means a counted pointer let go of it.
		throw Beagle_InternalExceptionM("Object deleted after its owner released it: a pointer released a reference it did not count.");
	}
	if((lValue & eUncountedFlag) != 0) {
		std::string lMessage = "Object deleted while an owner still marks its references as uncounted (";
		lMessage += uint2str((lValue & eOwnerMask) / eOwnerUnit);
		lMessage += " owner(s), ";
		lMessage += uint2str(lValue & eOwnedCountMask);
		lMessage += " counted reference(s))";
		throw Beagle_InternalExceptionM(lMessage);
	}
	if(lValue != 0) {
		std::string lMessage = "Reference counter of actual object is non-zero (value: ";
		lMessage += uint2str(lValue);
		lMessage += ")";
		throw Beagle_InternalExceptionM(lMessage);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an owner that keeps this object alive and lets
 *    Beagle::UncountedPointerT hold it without counting.
 *  \return True if the object is now marked (isUncounted()); false, with nothing
 *    changed, if it is not marked and already has 2^24 or more counted references,
 *    which the marked layout cannot hold (the object then stays counted, which is
 *    always correct).
 *  \throw Beagle::RunTimeException If the object already has 126 owners.
 *
 *  Each successful call must be matched by one removeUncountedOwner() from the
 *  same owner. Call it before other threads can reach the object through
 *  Beagle::UncountedPointerT handles, outside parallel regions. Handles that
 *  counted the object before it was marked keep counting it: each one records
 *  whether it counted, and gives its count back when it is destroyed. See \ref ObjPt, Objects with uncounted references.
 */
bool Object::addUncountedOwner()
{
	Beagle_StackTraceBeginM();
	unsigned int lOld = mRefCounter.load(std::memory_order_relaxed);
	for(;;) {
		unsigned int lNew = 0;
		if((lOld & eUncountedFlag) == 0) {
			if(lOld > eOwnedCountMask) return false;
			lNew = lOld | eUncountedFlag | eOwnerUnit;
		} else if((lOld & eOwnerMask) == eOwnerMask) {
			// Released by its last owner in a Debug build and still held by counted
			// pointers (a set kept by the program): a new owner takes it up again.
			lNew = (lOld & ~eOwnerMask) | eOwnerUnit;
		} else {
			if((lOld & eOwnerMask) == (eOwnerMask - eOwnerUnit))
				throw Beagle_RunTimeExceptionM("An object cannot have more than 126 owners of its uncounted references.");
			lNew = lOld + eOwnerUnit;
		}
		if(mRefCounter.compare_exchange_weak(lOld, lNew, std::memory_order_acq_rel, std::memory_order_relaxed)) return true;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes an owner added by addUncountedOwner().
 *  \return True if the object has no owner and no counted reference left: the
 *    caller must then delete it. False otherwise; once the last owner is gone,
 *    the object is counted again, and its last counted pointer deletes it.
 *    A Debug build of the library always returns false for the last owner: it
 *    keeps the object allocated and marks it released (isReleasedByOwner()), so
 *    that Beagle::UncountedPointerT reports a later use instead of reading freed
 *    memory; the object is then never freed.
 *  \throw Beagle::InternalException If the object has no owner.
 *
 *  Once the last owner is removed, an Beagle::UncountedPointerT that still holds
 *  the object would count its release without having counted its reference: the
 *  trees and programs that hold the object must be destroyed before.
 */
bool Object::removeUncountedOwner()
{
	Beagle_StackTraceBeginM();
	unsigned int lOld = mRefCounter.load(std::memory_order_relaxed);
	for(;;) {
		if(((lOld & eUncountedFlag) == 0) || ((lOld & eOwnerMask) == eOwnerMask))
			throw Beagle_InternalExceptionM("Object::removeUncountedOwner() called on an object without owner.");
		unsigned int lNew = lOld - eOwnerUnit;
		if((lNew & eOwnerMask) == 0) {
#ifndef BEAGLE_NDEBUG
			lNew |= eOwnerMask; // Released: kept allocated, marked (see the Debug checks in \ref ObjPt).
#else                           // BEAGLE_NDEBUG
			lNew &= ~eUncountedFlag;
#endif                          // BEAGLE_NDEBUG
		}
		if(mRefCounter.compare_exchange_weak(lOld, lNew, std::memory_order_acq_rel, std::memory_order_relaxed)) {
#ifndef BEAGLE_NDEBUG
			if((lNew & eOwnerMask) == eOwnerMask) keepReleasedObject(this);
#endif // BEAGLE_NDEBUG
			return lNew == 0;
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks the count word before a refer() (called by refer() in Debug builds).
 *  \param inOldValue Value of the word before the increment.
 *  \throw Beagle::InternalException If the object is marked and its counted
 *    references already filled bits 0 to 23 (the increment overflowed into the
 *    owner field).
 *
 *  Defined in every build, like checkNoReferenceAtDestruction().
 */
void Object::checkRefer(unsigned int inOldValue) const
{
	Beagle_StackTraceBeginM();
	if(((inOldValue & eUncountedFlag) != 0) && ((inOldValue & eOwnedCountMask) == eOwnedCountMask))
		throw Beagle_InternalExceptionM("Object::refer(): an object with uncounted references has 2^24 counted references; the count overflowed into its owner field.");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks the count word before an unrefer() (called by unrefer() in Debug builds).
 *  \param inOldValue Value of the word before the decrement.
 *  \throw Beagle::InternalException If the object is marked and had no counted
 *    reference left: a counting pointer released a reference that was not
 *    counted, for example a GP node primitive changed through a reference to a
 *    plain Beagle::GP::Primitive::Handle.
 *
 *  Defined in every build, like checkNoReferenceAtDestruction(). The throw from
 *  a pointer's destructor ends the program with std::terminate.
 */
void Object::checkUnrefer(unsigned int inOldValue) const
{
	Beagle_StackTraceBeginM();
	if(((inOldValue & eUncountedFlag) != 0) && ((inOldValue & eOwnedCountMask) == 0))
		throw Beagle_InternalExceptionM("Object::unrefer(): a pointer released a reference to an object with uncounted references that was never counted (a reference held by a Beagle::UncountedPointerT released through an ordinary pointer).");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the name of the object.
 *  \return "Non-named Object"; subclasses such as Beagle::NamedObject return
 *    their own name.
 */
const std::string& Object::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string mName("Non-named Object");
	return mName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this object is equal to another; subclasses that can be compared override it.
 *  \param inRightObj Object compared with this one.
 *  \return Never returns in this class.
 *  \throw Beagle::InternalException Always: Object has no notion of equality.
 */
bool Object::isEqual(const Object&) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("isEqual", "Object", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this object orders before another; subclasses that can be sorted override it.
 *  \param inRightObj Object compared with this one.
 *  \return Never returns in this class.
 *  \throw Beagle::InternalException Always: Object has no order.
 */
bool Object::isLess(const Object&) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("isLess", "Object", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the object from an XML element; subclasses that can be read override it.
 *  \param inIter XML element to read.
 *  \throw Beagle::InternalException Always: Object has no content to read.
 *
 *  Classes whose reading needs more than the element provide another method
 *  instead (\c readWithSystem() for components and operators,
 *  \c readWithContext() for individuals), and their read() throws too.
 */
void Object::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "Object", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the XML that write() produces, as a string.
 *  \param inIndent Indentation flag passed to write().
 *  \param inIndentWidth Indentation width of the Beagle::XML::Streamer used; 0 (the
 *    default) writes everything on one line.
 *  \return The XML text. It is used in log messages and exception messages
 *    (Beagle::ObjectException).
 */
std::string Object::serialize(bool inIndent, unsigned int inIndentWidth) const
{
	Beagle_StackTraceBeginM();
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS, inIndentWidth);
	write(lStreamer, inIndent);
	std::string lStr = lOSS.str();
	return lStr;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the object into an XML streamer; subclasses that can be written override it.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented.
 *  \throw Beagle::InternalException Always: Object has no content to write.
 */
void Object::write(Beagle::XML::Streamer&, bool) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("write", "Object", getName());
	Beagle_StackTraceEndM();
}
