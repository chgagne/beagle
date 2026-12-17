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
 *  \file   Beagle/EC/MigrationBuffer.cpp
 *  \brief  Source code of class MigrationBuffer.
 *  \author Matthew Walker
 *  \author Christian Gagne
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Empties the three queues of the buffer.
 */
void MigrationBuffer::clear()
{
	mEmigrants.clear();
	mImmigrants.clear();
	mReplacedIndices.clear();
}


/*!
 *  \brief Copies another migration buffer into this one.
 *  \param inOriginal Migration buffer to copy; must be a MigrationBuffer.
 *  \param ioSystem Evolutionary system; its factory allocates the copies.
 *
 *  The emigrants and immigrants are deep copies, allocated by the factory from
 *  each individual's type; the replaced indices are copied as they are.
 */
void MigrationBuffer::copy(const Member& inOriginal, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	const MigrationBuffer& lOriginal = castObjectT<const MigrationBuffer&>(inOriginal);
	mEmigrants.resize(lOriginal.mEmigrants.size());
	const Factory& lFactory = ioSystem.getFactory();
	for(unsigned int i = 0; i < lOriginal.mEmigrants.size(); ++i) {
		const std::string&        lIndivTypeName = lOriginal.mEmigrants[i]->getType();
		Individual::Alloc::Handle lIndivAlloc =
			castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndivTypeName));
		mEmigrants[i] = castHandleT<Individual>(lIndivAlloc->allocate());
		mEmigrants[i]->copy(*lOriginal.mEmigrants[i], ioSystem);
	}
	mImmigrants.resize(lOriginal.mImmigrants.size());
	for(unsigned int i = 0; i < lOriginal.mImmigrants.size(); ++i) {
		const std::string&        lIndivTypeName = lOriginal.mImmigrants[i]->getType();
		Individual::Alloc::Handle lIndivAlloc =
			castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndivTypeName));
		mImmigrants[i] = castHandleT<Individual>(lIndivAlloc->allocate());
		mImmigrants[i]->copy(*lOriginal.mImmigrants[i], ioSystem);
	}
	mReplacedIndices = lOriginal.mReplacedIndices;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the member name of the buffer.
 *  \return `MigrationBuffer`, the name under which the deme stores it and the
 *    XML tag of the element.
 */
const std::string& MigrationBuffer::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string lName("MigrationBuffer");
	return lName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the buffer.
 *  \return `MigrationBuffer`, written as the `type` attribute of the element.
 */
const std::string& MigrationBuffer::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("MigrationBuffer");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends copies of the given individuals of the deme to the emigrant queue.
 *  \param inEmigrantIndices Indices in \p ioDeme of the emigrants, in the order
 *    they are queued; an index may appear more than once.
 *  \param ioDeme Deme of this buffer; it is not modified.
 *  \param ioContext Evolutionary context; its System's factory and History
 *    component are used.
 *
 *  Each emigrant is a deep copy, so later changes to the deme do not affect it.
 *  With a Beagle::History component, each copy receives a new history
 *  identifier and a trace with action `migration` whose parent is the original
 *  individual.
 */
void MigrationBuffer::insertEmigrants(const std::vector<unsigned int>& inEmigrantIndices,
                                      Deme&                            ioDeme,
                                      Context&                         ioContext)
{
	Beagle_StackTraceBeginM();
	const Factory&  lFactory = ioContext.getSystem().getFactory();
	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));
	for(unsigned int i = 0; i < inEmigrantIndices.size(); ++i) {
		Beagle_AssertM(inEmigrantIndices[i] < ioDeme.size());
		Beagle_NonNullPointerAssertM(ioDeme[inEmigrantIndices[i]]);
		const std::string&        lIndivTypeName = ioDeme[inEmigrantIndices[i]]->getType();
		Individual::Alloc::Handle lIndivAlloc =
			castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndivTypeName));
		Individual::Handle lIndivCopy = castHandleT<Individual>(lIndivAlloc->allocate());
		lIndivCopy->copy(*ioDeme[inEmigrantIndices[i]], ioContext.getSystem());
		mEmigrants.push_back(lIndivCopy);
		if(lHistory != NULL) {
			lHistory->allocateNewID(*(mEmigrants.back()));
			std::vector<HistoryID> lParent;
			HistoryID::Handle      lHID = castHandleT<HistoryID>(ioDeme[inEmigrantIndices[i]]->getMember("HistoryID"));
			if(lHID != NULL) lParent.push_back(*lHID);
			lHistory->trace(ioContext, lParent, mEmigrants.back(), "MigrationBuffer", "migration");
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends slots for immigrants, then fills as many as possible.
 *  \param inReplacedIndices Indices in \p ioDeme of the individuals to replace,
 *    in the order they are queued.
 *  \param ioDeme Deme of this buffer; immigrants already waiting replace its
 *    individuals at once.
 *
 *  Appends the indices to the slot queue, then calls mergeImmigrantsToDeme().
 */
void MigrationBuffer::insertReplaced(const std::vector<unsigned int>& inReplacedIndices,
                                     Deme&                            ioDeme)
{
	Beagle_StackTraceBeginM();
	for(unsigned int i = 0; i < inReplacedIndices.size(); ++i) {
		mReplacedIndices.push_back(inReplacedIndices[i]);
	}
	mergeImmigrantsToDeme(ioDeme);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Places waiting immigrants into waiting slots of the deme.
 *  \param ioDeme Deme of this buffer.
 *
 *  While both the immigrant queue and the slot queue are non-empty, replaces the
 *  individual at the first slot by the first immigrant (the handle itself, not a
 *  copy) and removes both from their queues. Does nothing if the deme is empty.
 */
void MigrationBuffer::mergeImmigrantsToDeme(Deme& ioDeme)
{
	Beagle_StackTraceBeginM();
	if(ioDeme.size() == 0) return;
	while((mImmigrants.empty() == false) && (mReplacedIndices.empty() == false)) {
		Beagle_AssertM(mReplacedIndices.front() < ioDeme.size());
		ioDeme[mReplacedIndices.front()] = mImmigrants.front();
		mReplacedIndices.pop_front();
		mImmigrants.pop_front();
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Moves emigrants of this buffer to the immigrant queue of another deme.
 *  \param inNbMigrants Number of emigrants to move, taken from the front of the
 *    emigrant queue.
 *  \param ioDestDeme Destination deme; a MigrationBuffer is added to it, from the
 *    factory's `MigrationBuffer` concept, if it has none.
 *  \param ioContext Evolutionary context; its factory and logger are used.
 *  \throw Beagle::RunTimeException If fewer than \p inNbMigrants emigrants are
 *    waiting.
 *
 *  After the move, calls mergeImmigrantsToDeme() on the destination, so the
 *  immigrants take the destination's waiting slots at once, if any.
 */
void MigrationBuffer::moveMigrants(unsigned int inNbMigrants,
                                   Deme&        ioDestDeme,
                                   Context&     ioContext)
{
	Beagle_StackTraceBeginM();
	if(inNbMigrants > mEmigrants.size()) {
		std::ostringstream lOSS;
		lOSS << "Number of migrants asked (" << inNbMigrants << ") is higher than the number of ";
		lOSS << "emigrants available (" << mEmigrants.size() << ") in original deme. Could not proceed.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}

	MigrationBuffer::Handle lDestMigBuffer =
		castHandleT<MigrationBuffer>(ioDestDeme.getMember("MigrationBuffer"));
	if(lDestMigBuffer == NULL) {
		const Factory&                 lFactory = ioContext.getSystem().getFactory();
		MigrationBuffer::Alloc::Handle lMigBufferAlloc =
			castHandleT<MigrationBuffer::Alloc>(lFactory.getConceptAllocator("MigrationBuffer"));
		lDestMigBuffer = castHandleT<MigrationBuffer>(lMigBufferAlloc->allocate());
		ioDestDeme.addMember(lDestMigBuffer);
	}

	// Move individual between migrations buffer.
	for(unsigned int i = 0; i < inNbMigrants; ++i) {
		lDestMigBuffer->mImmigrants.push_back(mEmigrants.front());
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"Emigrant moved into the migration buffer of another deme");
		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *mEmigrants.front());
		mEmigrants.pop_front();
	}
	lDestMigBuffer->mergeImmigrantsToDeme(ioDestDeme);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the buffer from its XML element, replacing its content.
 *  \param inIter XML element `MigrationBuffer` (format in the class description).
 *  \param ioContext Evolutionary context; its factory allocates the individuals,
 *    and its individual index and handle are set to each individual read, then
 *    restored.
 *  \throw Beagle::IOException If the tag is not `MigrationBuffer`, the `type`
 *    attribute is present and is not `MigrationBuffer`, a child of `Emigrants`
 *    or `Immigrants` is not an `Individual` element, an individual's type is
 *    unknown to the factory (or absent with no `Individual` concept), or
 *    `ReplacedIndices` holds anything but text.
 *
 *  Clears the buffer, then reads each `Individual` of `Emigrants` and
 *  `Immigrants` with the allocator of its `type` attribute, or of the factory's
 *  `Individual` concept when the attribute is absent. `ReplacedIndices` is read
 *  as unsigned integers separated by one character (a comma when written by
 *  writeContent()). Other child elements are ignored.
 */
void MigrationBuffer::readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "MigrationBuffer")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <MigrationBuffer> expected!");
	}

	// Be sure that the types are corresponding
	const std::string& lIndivType = inIter->getAttribute("type");
	if((lIndivType.empty() == false) && (lIndivType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lIndivType << "' mismatch type of the migration buffer '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	// Store current context
	unsigned int       lOldIndivIndex = ioContext.getIndividualIndex();
	Individual::Handle lOldIndivHandle = ioContext.getIndividualHandle();

	// Clear migration buffer before reading anything.
	clear();

	// Loop through <MigrationBuffer> elements.
	const Factory& lFactory = ioContext.getSystem().getFactory();
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		// Read emigrants
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Emigrants")) {
			for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
				if((lChild2->getType() != Beagle::XML::eData) || (lChild2->getValue() != "Individual")) {
					throw Beagle_IOExceptionNodeM(*lChild2, "tag <Individual> expected!");
				}
				const std::string&        lIndividualType = lChild2->getAttribute("type");
				Individual::Alloc::Handle lIndividualAlloc = NULL;
				if(lIndividualType.empty()) {
					lIndividualAlloc = castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
					if(lIndividualAlloc == NULL) {
						std::ostringstream lOSS;
						lOSS << "Individual object can't be read, ";
						lOSS << "it appears that its type is not given and that there is not ";
						lOSS << "valid concept allocator associated to it!";
						throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
					}
				} else {
					lIndividualAlloc = castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndividualType));
					if(lIndividualAlloc == NULL) {
						std::ostringstream lOSS;
						lOSS << "Type '" << lIndividualType << "' associated to migration buffer ";
						lOSS << "is not valid!";
						throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
					}
				}
				Individual::Handle lIndividual = castHandleT<Individual>(lIndividualAlloc->allocate());
				ioContext.setIndividualHandle(lIndividual);
				ioContext.setIndividualIndex(mEmigrants.size());
				lIndividual->readWithContext(lChild2, ioContext);
				mEmigrants.push_back(lIndividual);
			}
		}
		// Read immigrants
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Immigrants")) {
			for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
				if((lChild2->getType() != Beagle::XML::eData) || (lChild2->getValue() != "Individual")) {
					throw Beagle_IOExceptionNodeM(*lChild2, "tag <Individual> expected!");
				}
				const std::string&        lIndividualType = lChild2->getAttribute("type");
				Individual::Alloc::Handle lIndividualAlloc = NULL;
				if(lIndividualType.empty()) {
					lIndividualAlloc = castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
					if(lIndividualAlloc == NULL) {
						std::ostringstream lOSS;
						lOSS << "Individual object can't be read, ";
						lOSS << "it appears that its type is not given and that there is not ";
						lOSS << "valid concept allocator associated to it!";
						throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
					}
				} else {
					lIndividualAlloc = castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndividualType));
					if(lIndividualAlloc == NULL) {
						std::ostringstream lOSS;
						lOSS << "Type '" << lIndividualType << "' associated to migration buffer ";
						lOSS << "is not valid!";
						throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
					}
				}
				Individual::Handle lIndividual = castHandleT<Individual>(lIndividualAlloc->allocate());
				ioContext.setIndividualHandle(lIndividual);
				ioContext.setIndividualIndex(mImmigrants.size());
				lIndividual->readWithContext(lChild2, ioContext);
				mImmigrants.push_back(lIndividual);
			}
		}
		// Read replaced individual indices
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "ReplacedIndices")) {
			for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
				if(lChild2->getType() != Beagle::XML::eString) {
					throw Beagle_IOExceptionNodeM(*lChild2, "expected list of index!");
				}
				std::istringstream lISS(lChild2->getValue());
				while(lISS.good()) {
					unsigned int lValue;
					lISS >> lValue;
					mReplacedIndices.push_back(lValue);
					if(lISS.good() == false) break;
					int lDelim = lISS.get();
					if((lISS.good() == false) || (lDelim == -1)) break;
				}
			}
		}
	}

	// Restore context
	ioContext.setIndividualHandle(lOldIndivHandle);
	ioContext.setIndividualIndex(lOldIndivIndex);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the three queues into an XML streamer.
 *  \param ioStreamer XML streamer the content is written into, inside the
 *    `MigrationBuffer` element opened by Beagle::Member::write().
 *  \param inIndent Whether the XML output is indented.
 *
 *  Writes `Emigrants` and `Immigrants` with one `Individual` element each, in
 *  queue order, and `ReplacedIndices` with the indices separated by commas. The
 *  three elements are always written, possibly empty.
 */
void MigrationBuffer::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	// Write emigrants.
	ioStreamer.openTag("Emigrants", inIndent);
	for(unsigned int i = 0; i < mEmigrants.size(); ++i) {
		Beagle_NonNullPointerAssertM(mEmigrants[i]);
		mEmigrants[i]->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();

	// Write immigrants.
	ioStreamer.openTag("Immigrants", inIndent);
	for(unsigned int i = 0; i < mImmigrants.size(); ++i) {
		Beagle_NonNullPointerAssertM(mImmigrants[i]);
		mImmigrants[i]->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();

	// Write replaced individual indices.
	ioStreamer.openTag("ReplacedIndices", inIndent);
	if(mReplacedIndices.empty() == false) {
		std::ostringstream lOSS;
		for(unsigned int i = 0; i < mReplacedIndices.size(); ++i) {
			lOSS << mReplacedIndices[i];
			if(i != (mReplacedIndices.size() - 1)) lOSS << ',';
		}
		ioStreamer.insertStringContent(lOSS.str());
	}
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}
