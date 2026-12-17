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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/Deme.cpp
 *  \brief  Source code of class Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <algorithm>

using namespace Beagle;

// Doxygen workaround: the typedefs of Vivarium.hpp written "Deme::Bag::..." make
// Doxygen infer a namespace "Deme", to which it then attaches the definitions
// below. Each block therefore names its method with \fn, and the definitions
// are hidden from Doxygen between \cond and \endcond.


/*!
 *  \fn Beagle::Deme::Deme(unsigned int inN, Individual::Handle inModel)
 *  \brief Constructs a deme without members.
 *  \param inN Initial number of individuals.
 *  \param inModel Handle stored in each of the \p inN slots; the slots share
 *    this one object, which is not copied (NULL by default).
 */
//! \cond
Deme::Deme(unsigned int inN, Individual::Handle inModel) :
	Individual::Bag(inN, inModel)
{ }
//! \endcond


/*!
 *  \fn void Beagle::Deme::addMember(Member::Handle inMember)
 *  \brief Adds a member to the deme, under the member's name.
 *  \param inMember Member to add; its getName() is the key.
 *  \throw Beagle::RunTimeException If the deme already has a member of that name.
 */
//! \cond
void Deme::addMember(Member::Handle inMember)
{
	Beagle_StackTraceBeginM();
	MemberMap::const_iterator lIterMap = mMemberMap.find(inMember->getName());
	if(lIterMap != mMemberMap.end()) {
		std::ostringstream lOSS;
		lOSS << "A member named '" << inMember->getName();
		lOSS << "' is already present in the member map; ";
		lOSS << "could not add it.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	mMemberMap[inMember->getName()] = inMember;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::copy(const Deme& inOriginal, System& ioSystem)
 *  \brief Makes this deme a deep copy of another one.
 *  \param inOriginal Deme to copy.
 *  \param ioSystem Evolutionary system; its factory allocates the copies.
 *
 *  Replaces the member map and the individuals. Each member and each individual
 *  is allocated anew by the factory, from the allocator registered under its
 *  getType(), and filled with its own copy() method, so that the copy shares no
 *  object with \p inOriginal.
 */
//! \cond
void Deme::copy(const Deme& inOriginal, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	const Factory& lFactory = ioSystem.getFactory();

	// Copy members
	mMemberMap.clear();
	for(MemberMap::const_iterator lIterMap = inOriginal.mMemberMap.begin();
	    lIterMap != inOriginal.mMemberMap.end(); ++lIterMap) {
		const Member::Handle  lOrigMember = castHandleT<Member>(lIterMap->second);
		const std::string&    lMemberType = lOrigMember->getType();
		Member::Alloc::Handle lMemberAlloc =
			castHandleT<Member::Alloc>(lFactory.getAllocator(lMemberType));
		Member::Handle lMember = castHandleT<Member>(lMemberAlloc->allocate());
		lMember->copy(*lOrigMember, ioSystem);
		mMemberMap[lIterMap->first] = lMember;
	}

	// Copy individuals
	resize(inOriginal.size());
	for(unsigned int i = 0; i < inOriginal.size(); ++i) {
		const std::string&        lIndivTypeName = inOriginal[i]->getType();
		Individual::Alloc::Handle lIndivAlloc =
			castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndivTypeName));
		Individual::Handle lIndividual = castHandleT<Individual>(lIndivAlloc->allocate());
		lIndividual->copy(*inOriginal[i], ioSystem);
		(*this)[i] = lIndividual;
	}

	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn const std::string& Beagle::Deme::getName() const
 *  \brief Returns the name of the deme class.
 *  \return `Deme`, also the XML tag of the deme.
 */
//! \cond
const std::string& Deme::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string lName("Deme");
	return lName;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn const std::string& Beagle::Deme::getType() const
 *  \brief Returns the type of the deme, the name of its allocator in the factory.
 *  \return `Deme`, written in the `type` attribute.
 */
//! \cond
const std::string& Deme::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("Deme");
	return lType;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::read(Beagle::XML::ConstIterator inIter)
 *  \brief Always throws: a deme is read with readWithContext().
 *  \param inIter Not used.
 *  \throw Beagle::InternalException Always (undefined method).
 */
//! \cond
void Deme::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "Deme", getName());
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::readMembers(Beagle::XML::ConstIterator inIter, Context& ioContext)
 *  \brief Replaces the deme's members by those read from a list of XML elements.
 *  \param inIter First of the sibling nodes to read (the first child of the
 *    `<Deme>` element); the method goes through it and all its next siblings.
 *  \param ioContext Evolutionary context, passed to each member's
 *    readWithContext().
 *  \throw Beagle::IOException If no allocator matches a member's `type`
 *    attribute, or, when the attribute is absent, no concept allocator is
 *    registered under the member's name.
 *
 *  Clears the member map first. Every element other than `<Population>` is
 *  read as a member: the element's tag is its name, its `type` attribute its
 *  allocator; non-element nodes are skipped. A member present before the call
 *  and absent from the XML is therefore dropped.
 */
//! \cond
void Deme::readMembers(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	mMemberMap.clear();
	const Factory& lFactory = ioContext.getSystem().getFactory();
	for(Beagle::XML::ConstIterator lIter = inIter; lIter; ++lIter) {
		if(lIter->getType() != Beagle::XML::eData) continue;
		if(lIter->getValue() == "Population") continue;
		const std::string&    lMemberName = lIter->getValue();
		const std::string&    lMemberType = lIter->getAttribute("type");
		Member::Alloc::Handle lMemberAlloc = NULL;
		if(lMemberType.empty()) {
			lMemberAlloc = castHandleT<Member::Alloc>(lFactory.getConceptAllocator(lMemberName));
			if(lMemberAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Member of name '" << lMemberName << "' can't be read; ";
				lOSS << "it appears that its type is not given and that there is not ";
				lOSS << "valid concept allocator associated to it!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		} else {
			lMemberAlloc = castHandleT<Member::Alloc>(lFactory.getAllocator(lMemberType));
			if(lMemberAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "It seems that type '" << lMemberType << "' associated to member '";
				lOSS << lMemberName << "' is not valid!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		}
		Member::Handle lMember = castHandleT<Member>(lMemberAlloc->allocate());
		lMember->readWithContext(lIter, ioContext);
		mMemberMap[lMemberName] = lMember;
	}
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::readPopulation(Beagle::XML::ConstIterator inIter, Context& ioContext)
 *  \brief Replaces the deme's individuals by those of a `<Population>` element.
 *  \param inIter The `<Population>` element.
 *  \param ioContext Evolutionary context; its individual handle and index are
 *    set to each individual while it is read, then restored.
 *  \throw Beagle::IOException If \p inIter is not a `<Population>` element, or
 *    if no allocator matches an individual's `type` attribute (or, when it is
 *    absent, no concept allocator `Individual` is registered).
 *
 *  Clears the deme, then allocates, appends and reads one individual per
 *  `<Individual>` child; other children are skipped and the `size` attribute is
 *  not checked. The individual is appended before it is read, so that the
 *  context's individual index is its index in the deme during the read.
 */
//! \cond
void Deme::readPopulation(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Population")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Population> expected!");
	}
	const Factory&     lFactory = ioContext.getSystem().getFactory();
	unsigned int       lPrevIndividualIndex = ioContext.getIndividualIndex();
	Individual::Handle lPrevIndividualHandle = ioContext.getIndividualHandle();
	clear();
	for(Beagle::XML::ConstIterator lIter = inIter->getFirstChild(); lIter; ++lIter) {
		if((lIter->getType() != Beagle::XML::eData) || (lIter->getValue() != "Individual")) continue;
		const std::string&        lIndividualType = lIter->getAttribute("type");
		Individual::Alloc::Handle lIndividualAlloc = NULL;
		if(lIndividualType.empty()) {
			lIndividualAlloc = castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
			if(lIndividualAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Individual object can't be read, ";
				lOSS << "it appears that its type is not given and that there is not ";
				lOSS << "valid concept allocator associated to it!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		} else {
			lIndividualAlloc = castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndividualType));
			if(lIndividualAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Type '" << lIndividualType << "' associated to individual object ";
				lOSS << "is not valid!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		}
		Individual::Handle lIndividual = castHandleT<Individual>(lIndividualAlloc->allocate());
		ioContext.setIndividualHandle(lIndividual);
		ioContext.setIndividualIndex(size());
		push_back(lIndividual);
		lIndividual->readWithContext(lIter, ioContext);
	}
	ioContext.setIndividualHandle(lPrevIndividualHandle);
	ioContext.setIndividualIndex(lPrevIndividualIndex);
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext)
 *  \brief Reads the deme from its `<Deme>` element.
 *  \param inIter The `<Deme>` element (format in the class description).
 *  \param ioContext Evolutionary context; the caller (Beagle::Vivarium) has set
 *    its deme handle and index to this deme.
 *  \throw Beagle::IOException If \p inIter is not a `<Deme>` element, if its
 *    `type` attribute is present and differs from getType(), or if a member or an
 *    individual cannot be read.
 *
 *  Reads the members with readMembers(), then each `<Population>` child with
 *  readPopulation(). Without a `<Population>` child the individuals are left as
 *  they were; with several, the last one wins.
 */
//! \cond
void Deme::readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Deme")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Deme> expected!");
	}
	// Be sure that the types are corresponding
	const std::string& lDemeType = inIter->getAttribute("type");
	if((lDemeType.empty() == false) && (lDemeType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lDemeType << "' mismatch type of the deme '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	// Read members
	readMembers(inIter->getFirstChild(), ioContext);
	// Read population
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Population")) {
			readPopulation(lChild, ioContext);
		}
	}
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn Member::Handle Beagle::Deme::removeMember(const std::string& inName)
 *  \brief Removes the member of a given name from the deme.
 *  \param inName Name of the member to remove.
 *  \return Handle to the removed member, a NULL handle if the deme had no member
 *    of that name.
 */
//! \cond
Member::Handle Deme::removeMember(const std::string& inName)
{
	Beagle_StackTraceBeginM();
	MemberMap::iterator lIterMap = mMemberMap.find(inName);
	if(lIterMap == mMemberMap.end()) return NULL;
	Member::Handle lMember = castHandleT<Member>(lIterMap->second);
	mMemberMap.erase(lIterMap);
	return lMember;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
 *  \brief Writes the deme as a `<Deme>` element.
 *  \param ioStreamer XML streamer to write the deme into.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Opens `<Deme type="...">` with getType(), writes the content with
 *  writeContent() and closes the element.
 */
//! \cond
void Deme::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Deme", inIndent);
	ioStreamer.insertAttribute("type", getType());
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
 *  \brief Writes the members, then the population, inside the deme's element.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether XML output should be indented.
 */
//! \cond
void Deme::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	writeMembers(ioStreamer, inIndent);
	writePopulation(ioStreamer, inIndent);
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::writeMembers(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
 *  \brief Writes each member as an element named after it.
 *  \param ioStreamer XML streamer to write the members into.
 *  \param inIndent Whether XML output should be indented.
 *
 *  The members are written in the order of the map, alphabetical by name; each
 *  element carries a `type` attribute (the member's getType()) and the member's
 *  writeContent().
 */
//! \cond
void Deme::writeMembers(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	for(MemberMap::const_iterator lIterMap = mMemberMap.begin();
	    lIterMap != mMemberMap.end(); ++lIterMap) {
		ioStreamer.openTag(lIterMap->first, inIndent);
		Member::Handle lMember = castHandleT<Member>(lIterMap->second);
		ioStreamer.insertAttribute("type", lMember->getType());
		lMember->writeContent(ioStreamer, inIndent);
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Deme::writePopulation(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
 *  \brief Writes the individuals inside a `<Population size="...">` element.
 *  \param ioStreamer XML streamer to write the population into.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Every slot of the deme must hold an individual (asserted in debug builds).
 */
//! \cond
void Deme::writePopulation(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Population", inIndent);
	ioStreamer.insertAttribute("size", uint2str(size()));
	for(unsigned int i = 0; i < size(); ++i) {
		Beagle_NonNullPointerAssertM((*this)[i]);
		(*this)[i]->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
//! \endcond
