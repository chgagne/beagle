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
 *  \brief Default constructor of Register::Description.
 */
Register::Description::Description(void) :
	mBrief("[No brief]"),
	mType(""),
	mDefaultValue(""),
	mDescription("[No description]")
{ }


/*!
 *  \brief Construct a Register::Description instance.
 *  \param inBrief Brief desccription of the parameter.
 *  \param inType Type of the parameter contained.
 *  \param inDefaultValue Default value of the parameter.
 *  \param inDescription Long description of the parameter.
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
 *  \brief Construct register class instance.
 */
Register::Register() :
	Component("Register"),
	mSystem(NULL)
{ }


/*!
 *  \brief Copy a register. The copy is not attached to any system.
 *  \param inOriginal Register to copy.
 *
 *  The system back pointer is not copied: the copy would otherwise log through,
 *  and outlive, a system it knows nothing about.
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
 *  \brief Assign a register. The system back pointer of this register is kept.
 *  \param inRightHand Register to copy from.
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
 *  \brief Add a new description in the register.
 *  \param inTag Tag of the entry.
 *  \param inDescription Description of the entry.
 *  \throw RunTimeException If the entry is already described.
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
 *  \brief Make a legacy (pre-2015) key stand for a current key.
 *  \param inTag Current key.
 *  \param inLegacyTag Legacy key, as used before Open BEAGLE 4.0.
 *
 *  A legacy key may stand for several current keys: before 2015, some keys
 *  were shared by the bit string, integer and float vector operators, which
 *  now each have their own. Packages call this method for their own keys, in
 *  their configure method; the current key need not be registered yet.
 *  Reading a legacy key from a configuration file or the command line sets
 *  every registered current key it stands for, see resolveKey; its deprecation
 *  message is logged once, at first use in the process. A legacy key that is
 *  itself registered is read as is. C++ calls with a legacy key are not
 *  translated, see warnLegacyKey.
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
 *  \brief Add a new entry in the register.
 *  \param inTag Tag of the entry.
 *  \param inEntry Value of the entry.
 *  \param inDescription Description of the entry.
 *  \throw RunTimeException If the entry is already in the register.
 *  \deprecated Replaced by method Register::insertEntry.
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
 *  \brief Delete an entry of the register.
 *  \param inTag Tag of the entry.
 *  \return Smart pointer to the deleted object.
 *  \throw RunTimeException If the entry is not in the register.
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
 *  \brief Get the description of the given entry.
 *  \param inTag Tag name of the entry.
 *  \throw RunTimeException If the tag is not registered.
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
 *  \brief Erase an argument from the command-line.
 *  \param inN Index of the argument to remove.
 *  \param ioArgc Number of elements on the command-line.
 *  \param ioArgv Elements of the command-line.
 *  \return Removed element of the command-line.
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
 *  \brief Insert an entry in the register.
 *  \param inTag Tag of the entry.
 *  \param inEntry Value of the entry.
 *  \param inDescription Description of the entry.
 *  \return Reference to the registered parameter (use this reference instead of the inEntry
 *          parameter).
 *  \throw RunTimeException If the entry is already in the register.
 *
 *  The tag is used as given: legacy keys are translated only when read from a
 *  configuration file or the command line. Registering a legacy key logs a
 *  warning that names its current keys, see warnLegacyKey.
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
 *  \brief To check whether a given tag-entry is registered.
 *  \param inTag Tag of the entry.
 *  \return True if an entry with the given tag is registred, false if not.
 */
bool Register::isRegistered(const std::string& inTag) const
{
	Beagle_StackTraceBeginM();

	Map::const_iterator lIterObj = mParameters.find(inTag);
	return (lIterObj != mParameters.end());

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Mark a legacy key as removed, with no current equivalent.
 *  \param inLegacyTag Legacy key, as used before Open BEAGLE 4.0.
 *  \param inReason One-line reason of the removal, given in the message logged
 *     when the key is read (see resolveKey). A registered key is not affected.
 */
void Register::markKeyRemoved(const std::string& inLegacyTag, const std::string& inReason)
{
	Beagle_StackTraceBeginM();
	mLegacyKeys.erase(inLegacyTag);
	mRemovedKeys[inLegacyTag] = inReason;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Translate a key read from a configuration file or the command line.
 *  \param inTag Key read.
 *  \param ioSystem System whose logger receives the messages.
 *  \return Registered keys to set: inTag itself if it is registered; the
 *     registered current keys of a legacy key; none for a removed or unknown key.
 *
 *  The deprecation message of a legacy key is logged once, at first use in the
 *  process, and names its registered current keys; if none is registered, the
 *  message names all its current keys and says they are not used by this
 *  program, and the caller reports the key as unknown. A removed key logs that it was removed
 *  and why, each time. An unknown key logs nothing: the caller reports it.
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
 *  \brief Modify the smart pointer of an entry in the register.
 *  \param inTag Tag of the entry.
 *  \param inNewEntry New entry that will replace to old one.
 *  \return Handle to the old entry.
 *  \throw RunTimeException If the entry is not found in the register.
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
 *  \brief Modify the description of an entry in the register.
 *  \param inTag Tag of the entry.
 *  \param inNewDescription New description that will replace to old one.
 *  \return Old description.
 *  \throw RunTimeException If the entry is not found in the register.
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
 *  \brief Read this register from a parse tree node.
 *  \param inNode Input parse tree node.
 *  \throw Beagle::IOException If reading from the stream problems occured.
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
 *  \brief Read register from given XML file.
 *  \param inFileName Name of file from which register is read.
 *  \param ioSystem Evolutionary system.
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
			"WARNING: file does not contain any valid system");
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
 *  \brief Read a register from a Beagle input stream.
 *  \param inIter XML iterator to read the register from.
 *  \param ioSystem Reference to evolutionary system.
 *  \throw Beagle::IOException If reading from the stream problems occured.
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
 *  \brief Set the default for an entry in the register.
 *  \param inTag Tag of the entry to which the default value is set.
 *  \param inValue Default value itself.
 *  \param inValueStr String representation of the default value.
 *
 *  The tag is used as given: legacy keys are translated only when read from a
 *  configuration file or the command line. A legacy tag logs a warning that
 *  names its current keys, see warnLegacyKey, and the default value applies to
 *  the legacy key only.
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
 *  \brief Warn that a C++ call used a legacy key, which it does not translate.
 *  \param inTag Key given to the call.
 *  \param inMethod Name of the Register method called.
 *
 *  Logs a warning naming the current keys of inTag if inTag is a legacy key
 *  declared with aliasLegacyKey, through the logger of the system set with
 *  setSystem (none if no system is set). Logged at each call: each one is a
 *  place in the code to port.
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
 *  \brief Write the long program usage.
 *  \param outStream Output stream.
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
 *  \brief Write the short program usage.
 *  \param outStream Output stream.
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
 *  \brief Write a register into a Beagle output stream.
 *  \param ioStreamer XML streamer to read the register to.
 *  \param inIndent Whether XML output should be indented.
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
