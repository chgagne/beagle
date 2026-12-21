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
 *  \file   Beagle/Core/Vivarium.cpp
 *  \brief  Source code of class Vivarium.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Constructs a vivarium of \p inN demes with no member.
 *  \param inN Number of demes.
 *  \param inModel Handle stored in every element; with the default NULL, the
 *    elements are NULL handles. The deme is not copied: a non-NULL model makes
 *    all elements point to the same deme.
 */
Vivarium::Vivarium(unsigned int inN, Deme::Handle inModel) :
	Deme::Bag(inN, inModel)
{ }


/*!
 *  \brief Adds a member, stored under its name (Beagle::Member::getName()).
 *  \param inMember Member to add.
 *  \throw Beagle::RunTimeException If a member of that name is already present;
 *    remove it first with removeMember() to replace it.
 */
void Vivarium::addMember(Member::Handle inMember)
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


/*!
 *  \brief Makes this vivarium a deep copy of another.
 *  \param inOriginal Vivarium copied.
 *  \param ioSystem Evolutionary system; its factory allocates the copies.
 *
 *  The member map is cleared, then each member of \p inOriginal is copied into
 *  a new object allocated by the factory under the member's type, with
 *  Beagle::Member::copy(). The vivarium is then resized to the number of demes
 *  of \p inOriginal, and each deme is replaced by a new deme of the same type,
 *  filled with Beagle::Deme::copy(). No object is shared with \p inOriginal.
 *  Does nothing when \p inOriginal is this vivarium.
 */
void Vivarium::copy(const Vivarium& inOriginal, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if(this == &inOriginal) return;  // a copy of itself changes nothing
	const Factory& lFactory = ioSystem.getFactory();

	// Copy members
	mMemberMap.clear();
	for(MemberMap::const_iterator lIterMap = inOriginal.mMemberMap.begin();
	    lIterMap != inOriginal.mMemberMap.end(); ++lIterMap) {
		Member::Handle        lOrigMember = castHandleT<Member>(lIterMap->second);
		const std::string&    lMemberType = lOrigMember->getType();
		Member::Alloc::Handle lMemberAlloc =
			castHandleT<Member::Alloc>(lFactory.getAllocator(lMemberType));
		Member::Handle lMember = castHandleT<Member>(lMemberAlloc->allocate());
		lMember->copy(*lOrigMember, ioSystem);
		mMemberMap[lIterMap->first] = lMember;
	}

	// Copy demes
	resize(inOriginal.size());
	for(unsigned int i = 0; i < inOriginal.size(); ++i) {
		const std::string&  lDemeTypeName = inOriginal[i]->getType();
		Deme::Alloc::Handle lDemeAlloc =
			castHandleT<Deme::Alloc>(lFactory.getAllocator(lDemeTypeName));
		Deme::Handle lDeme = castHandleT<Deme>(lDemeAlloc->allocate());
		lDeme->copy(*inOriginal[i], ioSystem);
		(*this)[i] = lDeme;
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the name of the vivarium.
 *  \return The string "Vivarium".
 */
const std::string& Vivarium::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string lName("Vivarium");
	return lName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the vivarium, written as its `type` attribute.
 *  \return The string "Vivarium", the name of its allocator in the factory.
 */
const std::string& Vivarium::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("Vivarium");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Not available: a vivarium is read with readWithContext().
 *  \param inIter Not used.
 *  \throw Beagle::InternalException Always.
 */
void Vivarium::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "Vivarium", getType());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the members of the vivarium, replacing those it holds.
 *  \param inIter Iterator on the first child of the `<Vivarium>` element; the
 *    method goes through it and its following siblings.
 *  \param ioContext Evolutionary context; gives the factory and is passed to
 *    each member's readWithContext().
 *  \throw Beagle::IOException If a member has no `type` attribute and no concept
 *    allocator is registered under its name, or if its type is not known to the
 *    factory.
 *
 *  The member map is cleared first. Every element other than `<Population>` is
 *  a member: its tag is the member's name and its `type` attribute the
 *  allocator's name. Without `type`, the factory's concept allocator for the
 *  name is used, so that `<Stats>` gives the class registered for the concept
 *  `Stats`. Text nodes and comments are skipped.
 */
void Vivarium::readMembers(Beagle::XML::ConstIterator inIter, Context& ioContext)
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


/*!
 *  \brief Reads the demes of the vivarium, replacing those it holds.
 *  \param inIter Iterator on the `<Population>` element.
 *  \param ioContext Evolutionary context; its deme handle and index are set to
 *    each deme while it is read, and restored afterwards.
 *  \throw Beagle::IOException If \p inIter is not a `<Population>` element, or
 *    if a deme's type cannot be allocated (no `type` attribute and no concept
 *    allocator `Deme`, or a type unknown to the factory).
 *
 *  The vivarium is emptied, then each `<Deme>` child is allocated by the factory
 *  (under its `type` attribute, or the concept `Deme` when absent), appended,
 *  and read with Beagle::Deme::readWithContext(). The deme is appended before it
 *  is read, so that the context's deme index is its position. Other children
 *  are skipped.
 */
void Vivarium::readPopulation(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Population")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Population> expected!");
	}
	const Factory& lFactory = ioContext.getSystem().getFactory();
	unsigned int   lPrevDemeIndex = ioContext.getDemeIndex();
	Deme::Handle   lPrevDemeHandle = ioContext.getDemeHandle();
	clear();
	for(Beagle::XML::ConstIterator lIter = inIter->getFirstChild(); lIter; ++lIter) {
		if((lIter->getType() != Beagle::XML::eData) || (lIter->getValue() != "Deme")) continue;
		const std::string&  lDemeType = lIter->getAttribute("type");
		Deme::Alloc::Handle lDemeAlloc = NULL;
		if(lDemeType.empty()) {
			lDemeAlloc = castHandleT<Deme::Alloc>(lFactory.getConceptAllocator("Deme"));
			if(lDemeAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Deme object can't be read, ";
				lOSS << "it appears that its type is not given and that there is not ";
				lOSS << "valid concept allocator associated to it!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		} else {
			lDemeAlloc = castHandleT<Deme::Alloc>(lFactory.getAllocator(lDemeType));
			if(lDemeAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Type '" << lDemeType << "' associated to deme object ";
				lOSS << "is not valid!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		}
		Deme::Handle lDeme = castHandleT<Deme>(lDemeAlloc->allocate());
		ioContext.setDemeHandle(lDeme);
		ioContext.setDemeIndex(size());
		push_back(lDeme);
		lDeme->readWithContext(lIter, ioContext);
	}
	ioContext.setDemeHandle(lPrevDemeHandle);
	ioContext.setDemeIndex(lPrevDemeIndex);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the vivarium, members and demes, from a `<Vivarium>` element.
 *  \param inIter Iterator on the `<Vivarium>` element.
 *  \param ioContext Evolutionary context, passed to the member and deme readers.
 *  \throw Beagle::IOException If \p inIter is not a `<Vivarium>` element, if its
 *    `type` attribute is given and differs from getType(), if it has more than
 *    one `<Population>` child, or if a member or deme cannot be read.
 *
 *  Calls readMembers() on the children, then readPopulation() on the
 *  `<Population>` child, if there is one (without it, the demes are kept). Beagle::Evolver::readVivarium() calls it when the
 *  evolution restarts from a milestone. See the class description for the
 *  format.
 */
void Vivarium::readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Vivarium")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Vivarium> expected!");
	}
	// Be sure that the types are corresponding
	const std::string& lVivariumType = inIter->getAttribute("type");
	if((lVivariumType.empty() == false) && (lVivariumType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lVivariumType << "' mismatch type of the vivarium '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	// Read members
	readMembers(inIter->getFirstChild(), ioContext);
	// Read population; a vivarium has one.
	Beagle::XML::ConstIterator lPopulation;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Population")) {
			if(lPopulation) throw Beagle_IOExceptionNodeM(*lChild, "a vivarium holds one <Population> element only!");
			lPopulation = lChild;
		}
	}
	if(lPopulation) readPopulation(lPopulation, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes the member stored under a name.
 *  \param inName Name of the member to remove.
 *  \return Handle to the member removed, or a NULL handle if there was no member
 *    of that name.
 */
Member::Handle Vivarium::removeMember(const std::string& inName)
{
	Beagle_StackTraceBeginM();
	MemberMap::iterator lIterMap = mMemberMap.find(inName);
	if(lIterMap == mMemberMap.end()) return NULL;
	Member::Handle lMember = castHandleT<Member>(lIterMap->second);
	mMemberMap.erase(lIterMap);
	return lMember;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the vivarium as a `<Vivarium>` element.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Opens `<Vivarium type="...">` (with getType()), writes the members and
 *  demes with writeContent(), and closes the element. See the class
 *  description for the format.
 */
void Vivarium::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Vivarium", inIndent);
	ioStreamer.insertAttribute("type", getType());
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the content of the `<Vivarium>` element: members, then demes.
 *  \param ioStreamer XML streamer written to, inside the open `<Vivarium>` element.
 *  \param inIndent Whether the output is indented.
 */
void Vivarium::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	writeMembers(ioStreamer, inIndent);
	writePopulation(ioStreamer, inIndent);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes each member as an element named after it.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  The members are written in the order of the map, alphabetical by name; each
 *  element carries the member's `type` attribute and holds what
 *  Beagle::Member::writeContent() writes.
 */
void Vivarium::writeMembers(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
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


/*!
 *  \brief Writes the demes in a `<Population>` element.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  The element's `size` attribute is the number of demes; each deme writes its
 *  own `<Deme>` element with Beagle::Deme::write(). The demes must not be NULL
 *  handles (asserted in debug builds).
 */
void Vivarium::writePopulation(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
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
