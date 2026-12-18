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
 *  \file   Beagle/Core/Register.cpp
 *  \brief  Source code of class Register.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <cstdio>
#include <cstring>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <mutex>
#include <set>
#include <stdexcept>

#ifdef BEAGLE_HAVE_LIBZ
#include "gzstream.h"
#endif // BEAGLE_HAVE_LIBZ

using namespace Beagle;


namespace
{

/*!
 *  \brief Tell whether a legacy key is translated for the first time in this process.
 *  \param inLegacyTag Legacy key being translated.
 *  \return True the first time a given key is passed, false afterwards.
 */
bool firstLegacyKeyResolution(const std::string& inLegacyTag)
{
	static std::mutex            lMutex;
	static std::set<std::string> lSeen;
	std::lock_guard<std::mutex>  lLock(lMutex);
	return lSeen.insert(inLegacyTag).second;
}

/*!
 *  \brief Read a register entry, naming its key in the message of an IOException.
 *  \param ioEntry Entry read.
 *  \param inIter XML iterator on the value.
 *  \param inTag Key of the entry.
 *  \param inReadTag Key read from the file, if different (a legacy key).
 */
void readEntry(Beagle::Object& ioEntry, Beagle::XML::ConstIterator inIter, const std::string& inTag,
               const std::string& inReadTag)
{
	try {
		ioEntry.read(inIter);
	} catch(Beagle::IOException& inException) {
		std::string lWhere = std::string("Register entry '") + inTag + "'";
		if(inReadTag != inTag) lWhere += std::string(" (set by legacy key '") + inReadTag + "')";
		inException.setMessage(lWhere + ": " + inException.getMessage());
		throw;
	}
}

/*!
 *  \brief Quote and join keys: 'a', 'a' or 'b', 'a', 'b' or 'c'.
 */
std::string joinKeys(const std::vector<std::string>& inKeys)
{
	std::string lJoined;
	for(unsigned int i = 0; i < inKeys.size(); ++i) {
		if(i > 0) lJoined += (i + 1 == inKeys.size()) ? " or " : ", ";
		lJoined += "'" + inKeys[i] + "'";
	}
	return lJoined;
}

}


/*!
 *  \brief Constructs an empty description ("[No brief]", no type, no default).
 */
Register::Description::Description(void) :
	mBrief("[No brief]"),
	mType(""),
	mDefaultValue(""),
	mDescription("[No description]")
{ }


/*!
 *  \brief Constructs a description.
 *  \param inBrief One line, shown by `-OBusage`.
 *  \param inType Name of the value's type as shown to users ("UInt", "Double",
 *    "UIntArray"...); it should match the class of the registered object.
 *  \param inDefaultValue Default value as text, shown by `-OBhelp`.
 *  \param inDescription Full description, shown by `-OBhelp` and in the manual.
 */
Register::Description::Description(const std::string& inBrief,
                                   const std::string& inType,
                                   const std::string& inDefaultValue,
                                   const std::string& inDescription) :
	mBrief(inBrief),
	mType(inType),
	mDefaultValue(inDefaultValue),
	mDescription(inDescription)
{ }


/*!
 *  \brief Constructs an empty register, attached to no system.
 */
Register::Register() :
	Component("Register"),
	mSystem(NULL)
{ }


/*!
 *  \brief Copies a register. The copy is attached to no system.
 *  \param inOriginal Register to copy.
 *
 *  The entries are copied as handles: the copy shares its value objects with the
 *  original. The system back pointer is not copied: the copy would otherwise log
 *  through, and outlive, a system it knows nothing about.
 */
Register::Register(const Register& inOriginal) :
	Component(inOriginal),
	mParameters(inOriginal.mParameters),
	mDefaultValues(inOriginal.mDefaultValues),
	mDescriptions(inOriginal.mDescriptions),
	mOperatorUsed(inOriginal.mOperatorUsed),
	mLegacyKeys(inOriginal.mLegacyKeys),
	mRemovedKeys(inOriginal.mRemovedKeys),
	mSystem(NULL)
{ }


/*!
 *  \brief Assigns a register; this register stays attached to its own system.
 *  \param inRightHand Register to copy from.
 *  \return This register.
 *
 *  As with the copy constructor, the entries are shared handles.
 */
Register& Register::operator=(const Register& inRightHand)
{
	if(this != &inRightHand) {
		Component::operator=(inRightHand);
		mParameters = inRightHand.mParameters;
		mDefaultValues = inRightHand.mDefaultValues;
		mDescriptions = inRightHand.mDescriptions;
		mOperatorUsed = inRightHand.mOperatorUsed;
		mLegacyKeys = inRightHand.mLegacyKeys;
		mRemovedKeys = inRightHand.mRemovedKeys;
	}
	return *this;
}


/*!
 *  \brief Adds the description of a key.
 *  \param inTag Key.
 *  \param inDescription Its description.
 *  \throw Beagle::RunTimeException If the key already has a description.
 */
void Register::addDescription(const std::string& inTag, const Description& inDescription)
{
	Beagle_StackTraceBeginM();

	DescriptionMap::const_iterator lIterDescrip = mDescriptions.find(inTag);
	if(lIterDescrip != mDescriptions.end()) {
		std::string lMessage = "The entry '";
		lMessage += inTag;
		lMessage += "' is already described!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	mDescriptions[inTag] = inDescription;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Makes a legacy key (from before Open BEAGLE 4.0) stand for a current key.
 *  \param inTag Current key.
 *  \param inLegacyTag Legacy key.
 *
 *  A legacy key may stand for several current keys: before 4.0, some keys were
 *  shared by the bit string, integer and float vector operators, which now each
 *  have their own. Packages call this method for their keys in their
 *  `configure()` method; the current key need not be registered yet. Reading a
 *  legacy key from a configuration file or the command line sets every
 *  registered current key it stands for (see resolveKey()); its deprecation
 *  message is logged once, at first use in the process. A legacy key that is
 *  itself registered is read as is. Calling this method for a key marked removed
 *  cancels the removal. C++ calls with a legacy key are not translated (see
 *  warnLegacyKey()).
 */
void Register::aliasLegacyKey(const std::string& inTag, const std::string& inLegacyTag)
{
	Beagle_StackTraceBeginM();
	mRemovedKeys.erase(inLegacyTag);
	std::vector<std::string>& lTags = mLegacyKeys[inLegacyTag];
	if(std::find(lTags.begin(), lTags.end(), inTag) == lTags.end()) lTags.push_back(inTag);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an entry; use insertEntry() instead.
 *  \param inTag Key.
 *  \param inEntry Value object.
 *  \param inDescription Description.
 *  \throw Beagle::RunTimeException If the key is already registered or described.
 *  \deprecated Replaced by insertEntry(), which returns the existing entry
 *    instead of throwing, so that several operators can share a key. This method
 *    prints a warning to `std::cerr` at each call.
 */
void Register::addEntry(const std::string& inTag, Object::Handle inEntry, const Register::Description& inDescription)
{
	Beagle_StackTraceBeginM();

	std::cerr << "WARNING: when adding entry for parameter '" << inTag;
	std::cerr << "' in Open BEAGLE register: method 'Register::addEntry' is deprecated,";
	std::cerr << "use method 'Register::insertEntry' instead!" << std::endl;
	Map::const_iterator lIterObj = mParameters.find(inTag);
	if(lIterObj != mParameters.end()) {
		std::string lMessage = "The entry '";
		lMessage += inTag;
		lMessage += "' is already in the register!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	mParameters[inTag] = inEntry;
	addDescription(inTag, inDescription);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes an entry and its description.
 *  \param inTag Key.
 *  \return The value object that was registered.
 *  \throw Beagle::RunTimeException If the key is not registered, or has no
 *    description (the entry is then removed but its description lookup failed).
 *
 *  Objects that kept a handle to the value keep it; they no longer share it with
 *  the register.
 */
Object::Handle Register::deleteEntry(const std::string& inTag)
{
	Beagle_StackTraceBeginM();

	Map::iterator lIterObj = mParameters.find(inTag);
	if(lIterObj == mParameters.end()) {
		std::string lMessage = "The entry '";
		lMessage += inTag;
		lMessage += "' is not registered!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	Object::Handle lObjHandle = lIterObj->second;
	mParameters.erase(lIterObj);
	DescriptionMap::iterator lIterDescrip = mDescriptions.find(inTag);
	if(lIterDescrip == mDescriptions.end()) {
		std::string lMessage = "No description for entry '";
		lMessage += inTag;
		lMessage += "'!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	mDescriptions.erase(lIterDescrip);
	return lObjHandle;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the description of a key.
 *  \param inTag Key.
 *  \return Its description.
 *  \throw Beagle::RunTimeException If the key has no description.
 */
const Register::Description& Register::getDescription(const std::string& inTag) const
{
	Beagle_StackTraceBeginM();

	DescriptionMap::const_iterator lIterDescrip = mDescriptions.find(inTag);
	if(lIterDescrip == mDescriptions.end()) {
		std::string lMessage = "No description for entry '";
		lMessage += inTag;
		lMessage += "'!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	return lIterDescrip->second;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes one argument from a command line.
 *  \param inN Index of the argument, in [1, ioArgc - 1].
 *  \param ioArgc Argument count, decremented.
 *  \param ioArgv Argument vector; the following arguments are shifted down and
 *    the last slot is set to NULL.
 *  \return The removed argument.
 *  \throw Beagle::AssertException If \p inN is out of range (Debug builds).
 */
char* Register::eraseArg(int inN, int& ioArgc, char**& ioArgv) const
{
	Beagle_StackTraceBeginM();

	Beagle_BoundCheckAssertM(inN, 1, (ioArgc - 1));
	char* lTemp = ioArgv[inN];
	for(int i = inN; i < ioArgc - 1; i++) ioArgv[i] = ioArgv[i + 1];
	ioArgv[ioArgc - 1] = NULL;
	ioArgc--;
	return lTemp;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers a key, or returns the value already registered under it.
 *  \param inTag Key, used as written (see the class description for legacy keys).
 *  \param inEntry Value object to register when the key is new. It holds the
 *    default value.
 *  \param inDescription Description to record when the key is new.
 *  \return The registered value object. Callers keep this handle, not \p inEntry:
 *    when the key was already registered, \p inEntry is not used.
 *  \throw Beagle::IOException If setEntryDefaultValue() gave the key a default
 *    as text that \p inEntry cannot read.
 *
 *  When the key is new: if setEntryDefaultValue() gave it a default object,
 *  that object and its text replace \p inEntry and the description's default;
 *  if it gave a default as text, \p inEntry reads that text and is registered,
 *  with the text as the description's default; otherwise \p inEntry is
 *  registered. When the key exists, nothing changes and
 *  \p inDescription is ignored. Registering a legacy key logs a warning naming its
 *  current keys (warnLegacyKey()).
 */
Object::Handle Register::insertEntry(const std::string& inTag, Object::Handle inEntry,
                                     const Register::Description& inDescription)
{
	Beagle_StackTraceBeginM();

	Map::const_iterator lIterObj = mParameters.find(inTag);
	// Parameter not registered yet.
	if(lIterObj == mParameters.end()) {
		warnLegacyKey(inTag, "insertEntry");
		mDescriptions[inTag] = inDescription;
		DefaultValuesMap::const_iterator lIterDefVal = mDefaultValues.find(inTag);
		if(lIterDefVal == mDefaultValues.end()) {
			mParameters[inTag] = inEntry;
		} else if(lIterDefVal->second.first == NULL) {
			// Default given as text: read by the registering operator's object.
			Beagle::XML::Node lNode(lIterDefVal->second.second, Beagle::XML::eString);
			try {
				inEntry->read(Beagle::XML::ConstIterator(&lNode));
			} catch(Beagle::IOException& inException) {
				inException.setMessage(std::string("Default value of register entry '") + inTag +
				                       "' (setEntryDefaultValue): " + inException.getMessage());
				throw;
			}
			mParameters[inTag] = inEntry;
			mDescriptions[inTag].mDefaultValue = lIterDefVal->second.second;
		} else {
			mParameters[inTag] = lIterDefVal->second.first;
			mDescriptions[inTag].mDefaultValue = lIterDefVal->second.second;
		}
		lIterObj = mParameters.find(inTag);
	}
	return lIterObj->second;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether a key is registered.
 *  \param inTag Key, used as written (a legacy key is not translated).
 *  \return True if the key has a value in the register.
 */
bool Register::isRegistered(const std::string& inTag) const
{
	Beagle_StackTraceBeginM();

	Map::const_iterator lIterObj = mParameters.find(inTag);
	return (lIterObj != mParameters.end());

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Marks a legacy key as removed, with no current equivalent.
 *  \param inLegacyTag Legacy key, as used before Open BEAGLE 4.0.
 *  \param inReason One-line reason, given in the message logged when the key is
 *    read (see resolveKey()).
 *
 *  Cancels an alias of the key made with aliasLegacyKey(). A registered key is not
 *  affected: it is still read as is.
 */
void Register::markKeyRemoved(const std::string& inLegacyTag, const std::string& inReason)
{
	Beagle_StackTraceBeginM();
	mLegacyKeys.erase(inLegacyTag);
	mRemovedKeys[inLegacyTag] = inReason;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Translates a key read from a configuration file or the command line.
 *  \param inTag Key read.
 *  \param ioSystem System whose logger receives the messages.
 *  \return The registered keys to set: \p inTag itself if it is registered; the
 *    registered current keys of a legacy key; none for a removed or unknown key.
 *
 *  The deprecation message of a legacy key is logged once, at first use in the
 *  process, and names its registered current keys; if none is registered, the
 *  message names all its current keys and says they are not used by this
 *  program, and the caller reports the key as unknown. A removed key logs, at each
 *  read, that it was removed and why. An unknown key logs nothing: the caller
 *  reports it.
 */
std::vector<std::string> Register::resolveKey(const std::string& inTag, System& ioSystem) const
{
	Beagle_StackTraceBeginM();
	std::vector<std::string> lTags;
	if(mParameters.find(inTag) != mParameters.end()) {
		lTags.push_back(inTag);
		return lTags;
	}
	std::map<std::string, std::vector<std::string>>::const_iterator lIterLegacy = mLegacyKeys.find(inTag);
	if(lIterLegacy != mLegacyKeys.end()) {
		for(unsigned int i = 0; i < lIterLegacy->second.size(); ++i) {
			if(mParameters.find(lIterLegacy->second[i]) != mParameters.end()) {
				lTags.push_back(lIterLegacy->second[i]);
			}
		}
		if(firstLegacyKeyResolution(inTag)) {
			// With no current key registered, the legacy key does not apply to
			// this program: name its current keys without suggesting them.
			const std::string lMessage = lTags.empty() ? std::string(" (now ") + joinKeys(lIterLegacy->second) + std::string(", not used by this program).") : std::string("; use ") + joinKeys(lTags) + std::string(".");
			Beagle_AddToLogBufferM(
				ioSystem.getLogger(),
				Logger::eBasic,
				std::string("Parameter '") + inTag +
					std::string("' is deprecated since Open BEAGLE 4.0") + lMessage);
		}
		return lTags;
	}
	std::map<std::string, std::string>::const_iterator lIterRemoved = mRemovedKeys.find(inTag);
	if(lIterRemoved != mRemovedKeys.end()) {
		Beagle_AddToLogBufferM(
			ioSystem.getLogger(),
			Logger::eBasic,
			std::string("Parameter '") + inTag +
				std::string("' was removed in Open BEAGLE 4.0: ") + lIterRemoved->second);
	}
	return lTags;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the value object of a key.
 *  \param inTag Key.
 *  \param inNewEntry New value object.
 *  \return The previous value object.
 *  \throw Beagle::RunTimeException If the key is not registered.
 *
 *  Objects that kept a handle to the previous value keep using it; to change a
 *  value that operators share, modify the object in place instead.
 */
Object::Handle Register::modifyEntry(const std::string& inTag, Object::Handle inNewEntry)
{
	Beagle_StackTraceBeginM();

	Map::iterator lIterObj = mParameters.find(inTag);
	if(lIterObj == mParameters.end()) {
		std::string lMessage = "The entry '";
		lMessage += inTag;
		lMessage += "' is not registered!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	Object::Handle lObjHandle = lIterObj->second;
	lIterObj->second = inNewEntry;
	return lObjHandle;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the description of a key.
 *  \param inTag Key.
 *  \param inNewDescription New description.
 *  \return The previous description.
 *  \throw Beagle::RunTimeException If the key has no description.
 */
Register::Description Register::modifyDescription(const std::string& inTag, const Register::Description& inNewDescription)
{
	Beagle_StackTraceBeginM();
	DescriptionMap::iterator lIterDescrip = mDescriptions.find(inTag);
	if(lIterDescrip == mDescriptions.end()) {
		std::string lMessage = "The entry '";
		lMessage += inTag;
		lMessage += "' is not registered!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	Description lDescription = lIterDescrip->second;
	lIterDescrip->second = inNewDescription;
	return lDescription;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads entry values from a `Register` element, without a system.
 *  \param inNode Iterator on the `Register` element.
 *  \throw Beagle::IOException If the element is not a `Register`, an `Entry` has
 *    no `key` attribute, or a value does not parse as its type (the message names
 *    the key).
 *
 *  Each `Entry` whose key is registered, or is a legacy key of registered keys,
 *  sets those values in place. Unknown and removed keys are skipped silently, and
 *  no deprecation message is logged, since there is no logger: use
 *  readWithSystem() to have them reported.
 */
void Register::read(Beagle::XML::ConstIterator inNode)
{
	Beagle_StackTraceBeginM();

	if((inNode->getType() != Beagle::XML::eData) || (inNode->getValue() != "Register"))
		throw Beagle_IOExceptionNodeM(*inNode, "invalid node type or tag name!");
	for(Beagle::XML::ConstIterator lChild = inNode->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Entry")) {
			std::string lEntryKey = lChild->getAttribute("key");
			if(lEntryKey.empty())
				throw Beagle_IOExceptionNodeM(*lChild, "missing key attribute for this entry!");
			if(mParameters.find(lEntryKey) != mParameters.end()) {
				readEntry(*mParameters[lEntryKey], lChild->getFirstChild(), lEntryKey, lEntryKey);
				continue;
			}
			// Legacy key: set its registered current keys, with no message (no logger here)
			std::map<std::string, std::vector<std::string>>::const_iterator lIterLegacy =
				mLegacyKeys.find(lEntryKey);
			if(lIterLegacy == mLegacyKeys.end()) continue;
			for(unsigned int i = 0; i < lIterLegacy->second.size(); ++i) {
				Map::iterator lIterParam = mParameters.find(lIterLegacy->second[i]);
				if(lIterParam != mParameters.end()) readEntry(*lIterParam->second, lChild->getFirstChild(), lIterParam->first, lEntryKey);
			}
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the register entries of a configuration or milestone file.
 *  \param inFileName Name of the file; gzip-compressed files are read when the
 *    library is built with zlib (`BEAGLE_USE_ZLIB`).
 *  \param ioSystem System whose logger receives the messages.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *  \throw Beagle::IOException If the file is not well-formed XML or an entry
 *    cannot be read (see readWithSystem()).
 *
 *  Reads every `Register` element found under the `Beagle` root (`/Beagle//Register`),
 *  in document order, with readWithSystem(); a file with none, or with several,
 *  logs a warning.
 */
void Register::readFromFile(const std::string& inFileName, System& ioSystem)
{
	Beagle_StackTraceBeginM();

#ifdef BEAGLE_HAVE_LIBZ
	igzstream lStream(inFileName.c_str());
#else // BEAGLE_HAVE_LIBZ
	std::ifstream lStream(inFileName.c_str());
#endif // BEAGLE_HAVE_LIBZ
	if(lStream.good() == false) {
		throw Beagle_RunTimeExceptionM(std::string("Could not open file '") + inFileName + "'");
	}
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eBasic,
		std::string("Reading file '") + inFileName + "' for system configuration");
	Beagle::XML::Document lDocument(lStream, inFileName);
	lStream.close();
	Beagle::XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPos = lFinder.find("/Beagle//Register");
	if(!lPos) {
		Beagle_AddToLogBufferM(
			ioSystem.getLogger(),
			Beagle::Logger::eBasic,
			std::string("File '") + inFileName + "' has no Register element: it sets no register parameter");
	} else {
		// read all system instances
		readWithSystem(lPos, ioSystem);
		if((lPos = lFinder.findNext())) {
			Beagle_AddToLogBufferM(
				ioSystem.getLogger(),
				Beagle::Logger::eBasic,
				"WARNING: file contains multiple systems");
			do {
				readWithSystem(lPos, ioSystem);
			} while((lPos = lFinder.findNext()));
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads entry values from a `Register` element, logging what it does.
 *  \param inIter Iterator on the `Register` element.
 *  \param ioSystem System whose logger receives the messages.
 *  \throw Beagle::IOException If the element is not a `Register`, an `Entry` has
 *    no `key` attribute, or a value does not parse as its type (the message names
 *    the key, and the legacy key when one was used).
 *
 *  Each key is translated by resolveKey(); every key it returns is set in place,
 *  and the new value is logged at the trace level. A key that resolves to nothing
 *  is logged as unknown, unless it is a removed key (resolveKey() logs those).
 */
void Register::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Register"))
		throw Beagle_IOExceptionNodeM(*inIter, "invalid node type or tag name!");
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Entry")) {
			std::string lEntryKey = lChild->getAttribute("key");
			if(lEntryKey.empty())
				throw Beagle_IOExceptionNodeM(*lChild, "no key given for actual entry!");
			const std::vector<std::string> lTags = resolveKey(lEntryKey, ioSystem);
			if(lTags.empty()) {
				// A removed key was reported by resolveKey
				if(mRemovedKeys.find(lEntryKey) == mRemovedKeys.end()) {
					Beagle_AddToLogBufferM(
						ioSystem.getLogger(),
						Beagle::Logger::eBasic,
						std::string("WARNING: unknown parameter '") + lEntryKey + "'; not registered!");
				}
				continue;
			}
			for(unsigned int i = 0; i < lTags.size(); ++i) {
				readEntry(*mParameters[lTags[i]], lChild->getFirstChild(), lTags[i], lEntryKey);
				Beagle_AddToLogBufferM(
					ioSystem.getLogger(),
					Beagle::Logger::eTrace,
					std::string("Register entry '") + lTags[i] + std::string("' is now ") +
						mParameters[lTags[i]]->serialize());
			}
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Changes the default value of a key before it is registered.
 *  \param inTag Key, used as written.
 *  \param inValue Value object to register in place of the one the registering
 *    operator provides; its type must be the one that operator expects.
 *  \param inValueStr The default as text, for the description.
 *  \throw Beagle::RunTimeException If the key is already registered: call this
 *    method before the evolver is initialized.
 *
 *  insertEntry() applies the default when the key is first registered. A legacy
 *  key logs a warning naming its current keys (warnLegacyKey()), and the default
 *  then applies to the legacy key only, not to its current keys.
 */
void Register::setEntryDefaultValue(const std::string& inTag,
                                    Object::Handle     inValue,
                                    const std::string& inValueStr)
{
	Beagle_StackTraceBeginM();

	Map::const_iterator lIterParam = mParameters.find(inTag);
	if(lIterParam != mParameters.end()) {
		// Default value already registered.
		std::ostringstream lOSS;
		lOSS << "Could not set default value for entry '" << inTag;
		lOSS << "' as the entry is already registered; if you want to change the ";
		lOSS << "default value of a given parameter, you must change it before the ";
		lOSS << "parameter is registered.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	warnLegacyKey(inTag, "setEntryDefaultValue");
	mDefaultValues[inTag] = std::make_pair(inValue, inValueStr);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Changes the default value of a key before it is registered, as text.
 *  \param inTag Key, used as written.
 *  \param inValueStr The default as text, in the format of the key's type (as
 *    on the command line), for example "7" or "100/50".
 *  \throw Beagle::RunTimeException If the key is already registered: call this
 *    method before the evolver is initialized.
 *
 *  Unlike the other overload, the caller need not know the key's type: when the
 *  key is first registered, insertEntry() reads the text into the value object
 *  of the registering operator (strictly, as for a configuration file) and
 *  registers that object. If the text cannot be read, insertEntry() throws a
 *  Beagle::IOException that names the key. A legacy key logs a warning as with
 *  the other overload.
 */
void Register::setEntryDefaultValue(const std::string& inTag, const std::string& inValueStr)
{
	Beagle_StackTraceBeginM();
	setEntryDefaultValue(inTag, Object::Handle(), inValueStr);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Warns that a C++ call used a legacy key, which it does not translate.
 *  \param inTag Key given to the call.
 *  \param inMethod Name of the Register method called, for the message.
 *
 *  If \p inTag is a legacy key declared with aliasLegacyKey(), logs a warning
 *  naming its current keys through the logger of the system set with
 *  setSystem(); with no system set, nothing is logged. The warning is logged at
 *  each call: each call is a place in the code to port.
 */
void Register::warnLegacyKey(const std::string& inTag, const std::string& inMethod) const
{
	Beagle_StackTraceBeginM();
	if(mSystem == NULL) return;
	std::map<std::string, std::vector<std::string>>::const_iterator lIterLegacy = mLegacyKeys.find(inTag);
	if(lIterLegacy == mLegacyKeys.end()) return;
	Beagle_AddToLogBufferM(
		mSystem->getLogger(),
		Logger::eBasic,
		std::string("WARNING: '") + inTag + std::string("' is a legacy key; Register::") + inMethod +
			std::string(" does not translate it. Use ") + joinKeys(lIterLegacy->second) +
			std::string(" in C++ code."));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the long help of all the keys (`-OBhelp`).
 *  \param outStream Stream to write to; `std::cerr` by default.
 *
 *  For each described key, in key order: the key, its type and default value,
 *  then its full description wrapped at 74 columns.
 */
void Register::showHelp(std::ostream& outStream) const
{
	Beagle_StackTraceBeginM();

	for(DescriptionMap::const_iterator lIter = mDescriptions.begin(); lIter != mDescriptions.end(); ++lIter) {
		outStream << "  " << lIter->first;
		if(lIter->second.mType.empty() == false) {
			unsigned int lCountSize = lIter->first.size() + 2;
			Beagle_AssertM(lCountSize <= 46);
			outStream << std::string(46 - lCountSize, ' ');
			outStream << "<" << lIter->second.mType << "> (def: ";
			outStream << lIter->second.mDefaultValue << ")";
		}
		outStream << std::endl;
		std::string lDescription = lIter->second.mDescription;
		wrapString(lDescription, 74);
		std::string lBlank("    ");
		lDescription = lBlank + lDescription;
		for(unsigned int i = 0; i < lDescription.size(); i++) {
			if(lDescription[i] == '\n') lDescription.insert(i + 1, "    ");
		}
		outStream << lDescription << std::endl
		          << std::endl;
	}
	outStream << std::endl
	          << std::flush;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the short usage of all the keys (`-OBusage`).
 *  \param outStream Stream to write to; `std::cerr` by default.
 *
 *  One line per described key, in key order: the key, its type and its brief.
 */
void Register::showUsage(std::ostream& outStream) const
{
	Beagle_StackTraceBeginM();

	for(DescriptionMap::const_iterator lIter = mDescriptions.begin(); lIter != mDescriptions.end(); ++lIter) {
		outStream << " -OB" << lIter->first;
		unsigned int lCountSize = lIter->first.size() + 4;
		if(lIter->second.mType.empty() == false) {
			outStream << "=<" << lIter->second.mType << ">";
			lCountSize += lIter->second.mType.size() + 3;
		}
		Beagle_AssertM(lCountSize <= 46);
		outStream << std::string(46 - lCountSize, ' ');
		outStream << lIter->second.mBrief << std::endl;
	}
	outStream << std::endl
	          << std::flush;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the register as a `Register` element.
 *  \param ioStreamer Streamer to write to.
 *  \param inIndent Whether the `Entry` elements are indented.
 *
 *  Writes one `Entry` per registered key, sorted by key, holding the value as its
 *  object writes it (floating-point values with enough digits to read back
 *  exactly). Descriptions are not written.
 */
void Register::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag("Register", inIndent);
	std::set<std::string> lSortedKeys;
	for(Map::const_iterator lIter = mParameters.begin(); lIter != mParameters.end(); ++lIter) {
		lSortedKeys.insert(lIter->first);
	}
	for(std::set<std::string>::const_iterator lIter = lSortedKeys.begin(); lIter != lSortedKeys.end(); ++lIter) {
		Map::const_iterator            lParameter = mParameters.find(*lIter);
		DescriptionMap::const_iterator lDescription = mDescriptions.find(*lIter);
		if(lDescription != mDescriptions.end()) {
			std::ostringstream lOSS;
			lOSS << lParameter->first << " [";
			lOSS << lDescription->second.mType << "]: ";
			lOSS << lDescription->second.mDescription;
			//      ioStreamer.insertComment(lOSS.str());
		}
		ioStreamer.openTag("Entry", false);
		ioStreamer.insertAttribute("key", lParameter->first);
		lParameter->second->write(ioStreamer, false);
		ioStreamer.closeTag();
	}
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}
