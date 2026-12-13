/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2010 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle/Core/Factory.cpp
 *  \brief  Source code of class Factory.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2007/08/10 20:32:22 $
 */

#include "Beagle/Core.hpp"

#include <mutex>
#include <set>
#include <stdexcept>

using namespace Beagle;


namespace {

/*!
 *  \brief Tell whether a legacy name is resolved for the first time in this process.
 *  \param inLegacyName Legacy name being resolved.
 *  \return True the first time a given name is passed, false afterwards.
 */
bool firstLegacyResolution(const std::string& inLegacyName)
{
	static std::mutex lMutex;
	static std::set<std::string> lSeen;
	std::lock_guard<std::mutex> lLock(lMutex);
	return lSeen.insert(inLegacyName).second;
}

}


/*!
 *  \brief Construct object factory component.
 */
Factory::Factory() :
	Component("Factory"),
	mSystem(NULL)
{ }


/*!
 *  \brief Copy a factory. The copy is not attached to any system.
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
	mSystem(NULL)
{ }


/*!
 *  \brief Assign a factory. The system back pointer of this factory is kept.
 *  \param inRightHand Factory to copy from.
 */
Factory& Factory::operator=(const Factory& inRightHand)
{
	if(this != &inRightHand) {
		Component::operator=(inRightHand);
		mAllocatorMap = inRightHand.mAllocatorMap;
		mConceptMap = inRightHand.mConceptMap;
		mLegacyNames = inRightHand.mLegacyNames;
		mRemovedNames = inRightHand.mRemovedNames;
	}
	return *this;
}


/*!
 *  \brief Alias a type name to an already existing one in object factory.
 *  \param inTypeName Original name of type.
 *  \param inAlias Alias name of that type.
 *  \throw Beagle::RunTimeException If the original type name is not in the factory
 *     or if the alias is already in the factory.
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
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Make a legacy (pre-2015) name resolve to the allocator of a current name.
 *  \param inName Current name of the type.
 *  \param inLegacyName Legacy name, as used before Open BEAGLE 4.0.
 *  \throw Beagle::RunTimeException If the current name is not in the factory
 *     or if the legacy name is already in the factory.
 *
 *  Unlike aliasAllocator, the legacy name is resolved when it is looked up. Its
 *  deprecation message (level basic), naming the current name, is logged once, at
 *  first use in the process.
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
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Obtain allocator of a name that is not in the allocator map.
 *  \param inLegacyName Name looked up.
 *  \return Allocator of the current name if inLegacyName is a legacy name, NULL otherwise.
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
 *  \brief Mark a legacy name as removed, with no current equivalent.
 *  \param inLegacyName Legacy name, as used before Open BEAGLE 4.0.
 *  \param inReason One-line reason of the removal, given in the error message.
 *
 *  Resolving the name then throws a Beagle::RunTimeException that says it was removed
 *  and why, instead of reporting an unknown name. A name present in the allocator map
 *  is not affected.
 */
void Factory::markRemoved(const std::string& inLegacyName, const std::string& inReason)
{
	Beagle_StackTraceBeginM();
	mLegacyNames.erase(inLegacyName);
	mRemovedNames[inLegacyName] = inReason;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Translate a legacy name into its current name.
 *  \param inTypeName Name to translate.
 *  \return Current name if inTypeName is a legacy name, inTypeName otherwise.
 *  \throw Beagle::RunTimeException If the name was marked removed.
 *
 *  A name present in the allocator map is returned as is. The deprecation message of
 *  a legacy name is logged once, at first use in the process, through the logger of
 *  the system set with setSystem (none if no system is set). Code that names an
 *  object after the type name it was allocated with (such as the operators read
 *  from a configuration file) uses this method, so that the object carries the
 *  current name.
 */
std::string Factory::resolveTypeName(const std::string& inTypeName) const
{
	Beagle_StackTraceBeginM();
	if(mAllocatorMap.find(inTypeName) != mAllocatorMap.end()) return inTypeName;
	std::map<std::string,std::string>::const_iterator lIterLegacy = mLegacyNames.find(inTypeName);
	if(lIterLegacy != mLegacyNames.end()) {
		if((mSystem != NULL) && firstLegacyResolution(inTypeName)) {
			Beagle_AddToLogBufferM(
			    mSystem->getLogger(),
			    Logger::eBasic,
			    std::string("Name '")+inTypeName+
			    std::string("' is deprecated since Open BEAGLE 4.0; use '")+
			    lIterLegacy->second+std::string("'.")
			);
		}
		return lIterLegacy->second;
	}
	std::map<std::string,std::string>::const_iterator lIterRemoved = mRemovedNames.find(inTypeName);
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
 *  \brief Insert new allocator in object factory.
 *  \param inTypeName Name of type inserted.
 *  \param inAllocator Allocator associated to type.
 *  \throw Beagle::RunTimeException If the type name is already in the factory.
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
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Read a factory, obtain the different concept-type associations.
 *  \param inIter Iterator to the XML node to read the Factory from.
 *  \throw Beagle::IOException If the format is invalid.
 */
void Factory::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType()!=Beagle::XML::eData) || (inIter->getValue()!="Factory")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Factory> expected!");
	}
	for(Beagle::XML::ConstIterator lChild=inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType()==Beagle::XML::eData) && (lChild->getValue()=="Concept")) {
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
 *  \brief Read a Factory, obtain selection of default types for the different families.
 *  \param inIter Iterator to the XML node to read the Factory from.
 *  \param ioSystem System to use to read the type selector.
 *  \throw Beagle::IOException If the format is invalid.
 */
void Factory::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType()!=Beagle::XML::eData) || (inIter->getValue()!="Factory")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Factory> expected!");
	}
	for(Beagle::XML::ConstIterator lChild=inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType()==Beagle::XML::eData) && (lChild->getValue()=="Concept")) {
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
			    std::string("Type associated to concept '")+lConceptName+
			    std::string("' is now '")+getConceptTypeName(lConceptName)+std::string("'")
			);
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Remove allocator from the factory.
 *  \param inTypeName Type name of the allocator to remove.
 *  \return Allocator associated to the removed type name, NULL handle if unknown type.
 */
Allocator::Handle Factory::removeAllocator(const std::string& inTypeName)
{
	Beagle_StackTraceBeginM();
	Factory::AllocatorMap::iterator lIterAllocMap = mAllocatorMap.find(inTypeName);
	if(lIterAllocMap == mAllocatorMap.end()) return NULL;
	Allocator::Handle lAlloc = lIterAllocMap->second;
	mAllocatorMap.erase(lIterAllocMap);
	return lAlloc;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Remove concept from the factory.
 *  \param inConcept Name of concept to remove.
 *  \return Name of type associated to removed concept, empty string if concept was absent.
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
 *  \brief Associate a type name to a concept.
 *  \param inConcept Concept name that get a type associated.
 *  \param inTypeName Name of type associated to the concept.
 *  \throw Beagle::RunTimeException If given type name is not present in factory's allocator map.
 *
 *  A legacy name is stored as its current name.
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
 *  \brief Write concept map of the factory into a XML streamer.
 *  \param ioStreamer XML streamer to write factory concept map into.
 *  \param inIndent Whether XML output should be indented.
 */
void Factory::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Factory", inIndent);
	std::map< std::string, std::string > lSortedMap;
	for(Factory::ConceptMap::const_iterator lIter=mConceptMap.begin();
	        lIter!=mConceptMap.end(); ++lIter) {
		lSortedMap[lIter->first] = lIter->second;
	}
	for(std::map< std::string, std::string >::const_iterator lIterSM=lSortedMap.begin();
	        lIterSM!=lSortedMap.end(); ++lIterSM) {
		ioStreamer.openTag("Concept", false);
		ioStreamer.insertAttribute("name", lIterSM->first);
		ioStreamer.insertAttribute("type", lIterSM->second);
		ioStreamer.closeTag();
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
