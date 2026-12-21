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
 *  \file   Beagle/Core/Factory.cpp
 *  \brief  Source code of class Factory.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <atomic>
#include <mutex>
#include <set>
#include <stdexcept>

using namespace Beagle;


namespace
{

/*!
 *  \brief Tells whether a legacy name is resolved for the first time in this process.
 *  \param inLegacyName Legacy name being resolved.
 *  \return True the first time a given name is passed, false afterwards.
 *
 *  The set of names seen is shared by all factories of the process and
 *  protected by a mutex.
 */
bool firstLegacyResolution(const std::string& inLegacyName)
{
	static std::mutex            lMutex;
	static std::set<std::string> lSeen;
	std::lock_guard<std::mutex>  lLock(lMutex);
	return lSeen.insert(inLegacyName).second;
}

//! Source of the factory stamps (Beagle::Factory::mStamp): each value is given out once in the process.
std::atomic<unsigned long long> gFactoryStamps(1);

//! Entry of the per-thread cache of Beagle::Factory::findAllocator().
struct FactoryCacheEntry
{
	const Factory*     mFactory = NULL;    //!< Factory the allocator was found in; NULL for an unused entry.
	unsigned long long mStamp = 0;         //!< Stamp of that factory when the allocator was found.
	const std::string* mKey = NULL;        //!< Address of the name looked up: the fast test of a hit.
	std::string        mName;              //!< Name looked up, compared on a hit (the address alone may since belong to another string).
	const Allocator*   mAllocator = NULL;  //!< Allocator found, owned by the factory's table.
};

//! Per-thread cache of Beagle::Factory::findAllocator(): a few entries replaced in turn.
struct FactoryCache
{
	static constexpr unsigned int cSize = 8;  //!< Number of entries.
	FactoryCacheEntry             mEntries[cSize];  //!< Entries.
	unsigned int                  mNext = 0;  //!< Entry replaced at the next miss.
};

thread_local FactoryCache gFactoryCache;  //!< Cache of the calling thread.

}


/*!
 *  \brief Constructs an empty factory, the component named `Factory`, attached
 *    to no system.
 */
Factory::Factory() :
	Component("Factory"),
	mStamp(gFactoryStamps.fetch_add(1, std::memory_order_relaxed)),
	mSystem(NULL)
{ }


/*!
 *  \brief Copies a factory's tables. The copy is not attached to any system.
 *  \param inOriginal Factory to copy.
 *
 *  The system back pointer is not copied: the copy would otherwise log through,
 *  and outlive, a system it knows nothing about.
 */
Factory::Factory(const Factory& inOriginal) :
	Component(inOriginal),
	mAllocatorMap(inOriginal.mAllocatorMap),
	mConceptMap(inOriginal.mConceptMap),
	mLegacyNames(inOriginal.mLegacyNames),
	mRemovedNames(inOriginal.mRemovedNames),
	mStamp(gFactoryStamps.fetch_add(1, std::memory_order_relaxed)),
	mSystem(NULL)
{ }


/*!
 *  \brief Copies another factory's tables. The system back pointer of this
 *    factory is kept.
 *  \param inRightHand Factory to copy from.
 *  \return This factory.
 */
Factory& Factory::operator=(const Factory& inRightHand)
{
	if(this != &inRightHand) {
		Component::operator=(inRightHand);
		mAllocatorMap = inRightHand.mAllocatorMap;
		mConceptMap = inRightHand.mConceptMap;
		mLegacyNames = inRightHand.mLegacyNames;
		mRemovedNames = inRightHand.mRemovedNames;
		invalidateLookups();
	}
	return *this;
}


/*!
 *  \brief Inserts another name for a type already in the factory.
 *  \param inTypeName Name already in the allocator table.
 *  \param inAlias New name; it maps to the same allocator object.
 *  \throw Beagle::RunTimeException If \p inTypeName is not in the allocator
 *     table or if \p inAlias already is.
 *
 *  The alias is a full entry of the table: lookups find it directly, without
 *  message, and resolveTypeName() returns it unchanged.
 */
void Factory::aliasAllocator(const std::string& inTypeName, const std::string& inAlias)
{
	Beagle_StackTraceBeginM();
	Factory::AllocatorMap::const_iterator lIterType = mAllocatorMap.find(inTypeName);
	if(lIterType == mAllocatorMap.end()) {
		std::ostringstream lOSS;
		lOSS << "The type name '" << inTypeName;
		lOSS << "' is not present in the factory's allocator map; ";
		lOSS << "could not alias it";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	Factory::AllocatorMap::const_iterator lIterAlias = mAllocatorMap.find(inAlias);
	if(lIterAlias != mAllocatorMap.end()) {
		std::ostringstream lOSS;
		lOSS << "The type name '" << inAlias;
		lOSS << "' is already present in the factory's allocator map; ";
		lOSS << "could not make an alias using its name";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	mAllocatorMap[inAlias] = lIterType->second;
	invalidateLookups();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Makes a legacy (pre-4.0) name resolve to the allocator of a current name.
 *  \param inName Current name of the type.
 *  \param inLegacyName Legacy name, as used before Open BEAGLE 4.0.
 *  \throw Beagle::RunTimeException If the current name is not in the factory
 *     or if the legacy name is already in the factory.
 *
 *  Unlike aliasAllocator(), the legacy name is not inserted in the allocator
 *  table: it is translated by resolveTypeName() when it is looked up. Its
 *  deprecation message (level basic), naming the current name, is logged once, at
 *  first use in the process. A previous markRemoved() of the same name is undone.
 */
void Factory::aliasLegacyAllocator(const std::string& inName, const std::string& inLegacyName)
{
	Beagle_StackTraceBeginM();
	if(mAllocatorMap.find(inName) == mAllocatorMap.end()) {
		std::ostringstream lOSS;
		lOSS << "The type name '" << inName;
		lOSS << "' is not present in the factory's allocator map; ";
		lOSS << "could not make '" << inLegacyName << "' a legacy name of it";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	if(mAllocatorMap.find(inLegacyName) != mAllocatorMap.end()) {
		std::ostringstream lOSS;
		lOSS << "The type name '" << inLegacyName;
		lOSS << "' is already present in the factory's allocator map; ";
		lOSS << "could not make it a legacy name of '" << inName << "'";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	mRemovedNames.erase(inLegacyName);
	mLegacyNames[inLegacyName] = inName;
	invalidateLookups();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the allocator of a name that is not in the allocator table.
 *  \param inLegacyName Name looked up.
 *  \return Allocator of the current name if \p inLegacyName is a legacy name,
 *    NULL otherwise.
 *  \throw Beagle::RunTimeException If the name was marked removed.
 */
Allocator::Handle Factory::getLegacyAllocator(const std::string& inLegacyName) const
{
	Beagle_StackTraceBeginM();
	const std::string lName = resolveTypeName(inLegacyName);
	if(lName == inLegacyName) return NULL;
	Factory::AllocatorMap::const_iterator lIterAllocMap = mAllocatorMap.find(lName);
	if(lIterAllocMap == mAllocatorMap.end()) return NULL;
	return lIterAllocMap->second;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the allocator of a type name, without reference count traffic.
 *  \param inTypeName Type name, alias or legacy name. The lookup is fastest when
 *    it is a string that lives as long as the program and is passed again and
 *    again, such as the function-static name returned by the getType() of the
 *    library's types.
 *  \return The allocator, owned by the factory's allocator table; NULL if the name
 *    is unknown. The pointer stays valid until the allocator is removed from the
 *    table or the factory is destroyed; do not keep it beyond the current
 *    operation.
 *  \throw Beagle::RunTimeException If the name was marked removed in Open
 *    BEAGLE 4.0 (markRemoved()).
 *
 *  Gives the allocator getAllocator() gives, as a plain pointer, so that a
 *  lookup writes no reference count: the hot loops (copies of individuals,
 *  selection, hall-of-fame and elitism copies) call it from several threads at
 *  once on the same allocators. Each thread keeps a cache of the last few
 *  allocators found (8 entries, replaced in turn). An entry is used only if it
 *  was found in this factory, under its current stamp (any change to the
 *  allocator, legacy or removed name tables, or an assignment of the factory,
 *  gives the factory a new stamp, unique in the process, so that a factory
 *  destroyed and another built at its address do not share entries), for a
 *  name at the same address, and if that name still equals \p inTypeName. A
 *  hit is then a few comparisons and a short string comparison; a miss looks
 *  the tables up as getAllocator() does. An unknown name is not cached. A name
 *  held in a different string object at each call (a user getType() that
 *  builds its string, or one stored in each object) always misses: the result
 *  is right, but the lookup is as slow as getAllocator().
 *
 *  \par Threading
 *  Safe to call from several threads at once while the tables are only read
 *  (see the class description); the cache is per thread.
 */
const Allocator* Factory::findAllocator(const std::string& inTypeName) const
{
	Beagle_StackTraceBeginM();
	FactoryCache& lCache = gFactoryCache;
	for(unsigned int i = 0; i < FactoryCache::cSize; ++i) {
		const FactoryCacheEntry& lEntry = lCache.mEntries[i];
		if((lEntry.mKey == &inTypeName) && (lEntry.mFactory == this) && (lEntry.mStamp == mStamp) &&
		   (lEntry.mName == inTypeName)) {
			return lEntry.mAllocator;
		}
	}
	const Allocator* lAllocator = getAllocator(inTypeName).getPointer();
	if(lAllocator == NULL) return NULL;
	FactoryCacheEntry& lEntry = lCache.mEntries[lCache.mNext];
	lCache.mNext = (lCache.mNext + 1) % FactoryCache::cSize;
	lEntry.mFactory = this;
	lEntry.mStamp = mStamp;
	lEntry.mKey = &inTypeName;
	lEntry.mName = inTypeName;
	lEntry.mAllocator = lAllocator;
	return lAllocator;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Gives the factory a new stamp, so that the allocators cached by
 *    findAllocator() before the call are no longer used.
 *
 *  Called by every method that changes the allocator, legacy or removed name
 *  tables. A subclass that changes these tables through the protected members
 *  must call it after the change.
 */
void Factory::invalidateLookups()
{
	mStamp = gFactoryStamps.fetch_add(1, std::memory_order_relaxed);
}


/*!
 *  \brief Marks a legacy name as removed, with no current equivalent.
 *  \param inLegacyName Legacy name, as used before Open BEAGLE 4.0.
 *  \param inReason One-line reason of the removal, given in the error message.
 *
 *  Resolving the name then throws a Beagle::RunTimeException that says it was removed
 *  and why, instead of reporting an unknown name. A name present in the allocator map
 *  is not affected. A previous aliasLegacyAllocator() of the same name is undone.
 */
void Factory::markRemoved(const std::string& inLegacyName, const std::string& inReason)
{
	Beagle_StackTraceBeginM();
	mLegacyNames.erase(inLegacyName);
	mRemovedNames[inLegacyName] = inReason;
	invalidateLookups();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Translates a legacy name into its current name.
 *  \param inTypeName Name to translate.
 *  \return Current name if \p inTypeName is a legacy name, \p inTypeName otherwise.
 *  \throw Beagle::RunTimeException If the name was marked removed.
 *
 *  A name present in the allocator map is returned as is. The deprecation message of
 *  a legacy name is logged once, at first use in the process, through the logger of
 *  the system set with setSystem() (none if no system is set). Code that names an
 *  object after the type name it was allocated with (such as the operators read
 *  from a configuration file) uses this method, so that the object carries the
 *  current name.
 */
std::string Factory::resolveTypeName(const std::string& inTypeName) const
{
	Beagle_StackTraceBeginM();
	if(mAllocatorMap.find(inTypeName) != mAllocatorMap.end()) return inTypeName;
	std::map<std::string, std::string>::const_iterator lIterLegacy = mLegacyNames.find(inTypeName);
	if(lIterLegacy != mLegacyNames.end()) {
		if((mSystem != NULL) && firstLegacyResolution(inTypeName)) {
			Beagle_AddToLogBufferM(
				mSystem->getLogger(),
				Logger::eBasic,
				std::string("Name '") + inTypeName +
					std::string("' is deprecated since Open BEAGLE 4.0; use '") +
					lIterLegacy->second + std::string("'."));
		}
		return lIterLegacy->second;
	}
	std::map<std::string, std::string>::const_iterator lIterRemoved = mRemovedNames.find(inTypeName);
	if(lIterRemoved != mRemovedNames.end()) {
		std::ostringstream lOSS;
		lOSS << "Name '" << inTypeName << "' was removed in Open BEAGLE 4.0: ";
		lOSS << lIterRemoved->second;
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return inTypeName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Inserts the allocator of a type under a name.
 *  \param inTypeName Name of the type, usually its full C++ name
 *    (`Beagle::EC::SelectTournamentOp`).
 *  \param inAllocator Allocator of the type.
 *  \throw Beagle::RunTimeException If the name is already in the allocator table.
 */
void Factory::insertAllocator(const std::string& inTypeName, Allocator::Handle inAllocator)
{
	Beagle_StackTraceBeginM();
	Factory::AllocatorMap::const_iterator lIterAllocMap = mAllocatorMap.find(inTypeName);
	if(lIterAllocMap != mAllocatorMap.end()) {
		std::ostringstream lOSS;
		lOSS << "The type name '" << inTypeName;
		lOSS << "' is already present in the factory's allocator map; ";
		lOSS << "could not add it.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	mAllocatorMap[inTypeName] = inAllocator;
	invalidateLookups();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the concepts of a `<Factory>` element.
 *  \param inIter The `<Factory>` element (format in the class description).
 *  \throw Beagle::IOException If \p inIter is not a `<Factory>` element, or if a
 *    `<Concept>` lacks its `name` or `type` attribute or names an unknown type.
 *  \throw Beagle::RunTimeException If a type name was marked removed.
 *
 *  Sets each concept found with setConcept(); children other than `<Concept>`
 *  elements are ignored. Same as readWithSystem(), without the log messages.
 */
void Factory::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Factory")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Factory> expected!");
	}
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Concept")) {
			std::string lConceptName = lChild->getAttribute("name");
			if(lConceptName.empty()) {
				throw Beagle_IOExceptionNodeM(*lChild, "no name attribute given for current Concept tag!");
			}
			std::string lTypeName = lChild->getAttribute("type");
			if(lTypeName.empty()) {
				throw Beagle_IOExceptionNodeM(*lChild, "no type attribute given for current Concept tag!");
			}
			if(getAllocator(lTypeName) == NULL) {
				std::ostringstream lOSS;
				lOSS << "Type named '" << lTypeName;
				lOSS << "' does not exists in the internal allocator map of the Factory; ";
				lOSS << "could not associated to concept '" << lConceptName << "'.";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			setConcept(lConceptName, lTypeName);
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the concepts of a `<Factory>` element, logging each one.
 *  \param inIter The `<Factory>` element (format in the class description).
 *  \param ioSystem System whose logger receives one trace message per concept set.
 *  \throw Beagle::IOException If \p inIter is not a `<Factory>` element, or if a
 *    `<Concept>` lacks its `name` or `type` attribute or names an unknown type.
 *  \throw Beagle::RunTimeException If a type name was marked removed.
 *
 *  This is the method the System calls when it reads its components.
 */
void Factory::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Factory")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Factory> expected!");
	}
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Concept")) {
			std::string lConceptName = lChild->getAttribute("name");
			if(lConceptName.empty()) {
				throw Beagle_IOExceptionNodeM(*lChild, "no name attribute given for current Concept tag!");
			}
			std::string lTypeName = lChild->getAttribute("type");
			if(lTypeName.empty()) {
				throw Beagle_IOExceptionNodeM(*lChild, "no type attribute given for current Concept tag!");
			}
			if(getAllocator(lTypeName) == NULL) {
				std::ostringstream lOSS;
				lOSS << "Type named '" << lTypeName;
				lOSS << "' does not exists in the internal allocator map of the Factory; ";
				lOSS << "could not associated to concept '" << lConceptName << "'.";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			setConcept(lConceptName, lTypeName);
			Beagle_LogTraceM(
				ioSystem.getLogger(),
				std::string("Type associated to concept '") + lConceptName +
					std::string("' is now '") + getConceptTypeName(lConceptName) + std::string("'"));
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes a name from the allocator table.
 *  \param inTypeName Name to remove; legacy names are not resolved.
 *  \return The allocator the name mapped to, a NULL handle if the name was not
 *    in the table.
 *
 *  Other names of the same allocator (aliases) and the concepts that refer to
 *  the removed name are kept; getConceptAllocator() throws for such a concept.
 */
Allocator::Handle Factory::removeAllocator(const std::string& inTypeName)
{
	Beagle_StackTraceBeginM();
	Factory::AllocatorMap::iterator lIterAllocMap = mAllocatorMap.find(inTypeName);
	if(lIterAllocMap == mAllocatorMap.end()) return NULL;
	Allocator::Handle lAlloc = lIterAllocMap->second;
	mAllocatorMap.erase(lIterAllocMap);
	invalidateLookups();
	return lAlloc;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes a concept.
 *  \param inConcept Name of the concept to remove.
 *  \return The type name the concept mapped to, an empty string if the concept
 *    was not set.
 */
std::string Factory::removeConcept(const std::string& inConcept)
{
	Beagle_StackTraceBeginM();
	Factory::ConceptMap::iterator lIterConceptMap = mConceptMap.find(inConcept);
	if(lIterConceptMap == mConceptMap.end()) return std::string();
	std::string lTypeName = lIterConceptMap->second;
	mConceptMap.erase(lIterConceptMap);
	return lTypeName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the type that fills a concept, replacing the previous one.
 *  \param inConcept Concept name.
 *  \param inTypeName Type name, alias or legacy name.
 *  \throw Beagle::RunTimeException If the type name, once resolved, is not in
 *    the allocator table, or if it was marked removed.
 *
 *  A legacy name is stored as its current name; an alias is stored as is.
 */
void Factory::setConcept(const std::string& inConcept, const std::string& inTypeName)
{
	Beagle_StackTraceBeginM();
	const std::string lTypeName = resolveTypeName(inTypeName);
	if(mAllocatorMap.find(lTypeName) == mAllocatorMap.end()) {
		std::ostringstream lOSS;
		lOSS << "Type name '" << inTypeName << "' is not present in factory's allocator map; ";
		lOSS << "it thus can't be use as type name associated to concept '" << inConcept;
		lOSS << "'.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	mConceptMap[inConcept] = lTypeName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the concepts as a `<Factory>` element.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether XML output should be indented; the `<Concept>`
 *    elements themselves are written without indentation.
 *
 *  One `<Concept name="..." type="..."/>` element per concept, in alphabetical
 *  order of the concept names. The allocators are not written.
 */
void Factory::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Factory", inIndent);
	std::map<std::string, std::string> lSortedMap;
	for(Factory::ConceptMap::const_iterator lIter = mConceptMap.begin();
	    lIter != mConceptMap.end(); ++lIter) {
		lSortedMap[lIter->first] = lIter->second;
	}
	for(std::map<std::string, std::string>::const_iterator lIterSM = lSortedMap.begin();
	    lIterSM != lSortedMap.end(); ++lIterSM) {
		ioStreamer.openTag("Concept", false);
		ioStreamer.insertAttribute("name", lIterSM->first);
		ioStreamer.insertAttribute("type", lIterSM->second);
		ioStreamer.closeTag();
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
