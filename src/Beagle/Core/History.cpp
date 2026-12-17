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
 *  \file   Beagle/Core/History.cpp
 *  \brief  Source code of class History.
 *  \author Alexandre Devert
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an empty history component named "History".
 *
 *  The record is empty and the ID counter is 0; `hs.record.activated` is not
 *  known until registerParams() has run.
 */
History::History() :
	Component("History"),
	mTraces(0),
	mTracesFirst(0),
	mTracesCount(0)
{ }


/*!
 *  \brief Drops every trace held; the next ID allocated becomes the first ID.
 *
 *  The ID counter is kept, so IDs stay unique across flushes. Called by
 *  Beagle::EC::HistoryFlushOp once the traces have been written to a milestone;
 *  individuals whose ID is now below getFirstID() can no longer be traced until
 *  they receive a new ID (allocateNewID()).
 */
void History::flush()
{
	Beagle_StackTraceBeginM();

	mTracesFirst = mTracesCount;
	mTraces.clear();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the component; only logs a message.
 *  \param ioSystem System whose logger is used.
 */
void History::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle_LogDetailedM(
		ioSystem.getLogger(),
		"Post-initializing history component");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the record from a `History` element of a milestone.
 *  \param inIter XML iterator on the `History` element.
 *  \param ioSystem System whose factory allocates the context and the individuals.
 *  \throw Beagle::IOException If the element is not `History`, if `idfirst` or
 *    `idcounter` is missing, if an individual's type cannot be allocated, if an
 *    individual has no `HistoryID` member, or if its ID and variation name no
 *    entry of the traces read.
 *
 *  Reads every `Trace` child first, in document order: the trace read first gets
 *  index 0, that is ID `idfirst`, whatever its own `id` attribute says. Then each
 *  `Individual` child is allocated (from its `type` attribute or the
 *  `Individual` concept), read with a context of the system's `Context`
 *  concept, and attached to the entry named by its `HistoryID` member
 *  (trace ID - `idfirst`, entry variation). Other children are ignored. The
 *  register value `hs.record.activated` is not changed.
 */
void History::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "History"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <History> expected!");

	std::string lTracesFirstText = inIter->getAttribute("idfirst");
	if(lTracesFirstText.empty())
		throw Beagle_IOExceptionNodeM(*inIter, "attribute 'idfirst' of the tag <History> expected!");
	else
		mTracesFirst = str2uint(lTracesFirstText);

	std::string lTracesCountText = inIter->getAttribute("idcounter");
	if(lTracesCountText.empty())
		throw Beagle_IOExceptionNodeM(*inIter, "attribute 'idcounter' of the tag <History> expected!");
	else
		mTracesCount = str2uint(lTracesCountText);

	// Read all the traces first to create the history entries.
	mTraces.clear();
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Trace")) {
			HistoryTrace::Handle lHistoryTrace = new HistoryTrace();
			lHistoryTrace->read(lChild);
			mTraces.push_back(lHistoryTrace);
		}
	}

	// Read the individuals and store them in the history entries.
	const Factory&         lFactory = ioSystem.getFactory();
	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(lFactory.getConceptAllocator("Context"));
	Context::Handle lContext = castHandleT<Context>(lContextAlloc->allocate());
	lContext->setSystemHandle(&ioSystem);

	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Individual")) {

			// Instanciate individual
			std::string               lIndivTypeStr = lChild->getAttribute("type");
			Individual::Alloc::Handle lIndivAlloc = NULL;
			if(lIndivTypeStr.empty()) {
				lIndivAlloc = castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
				if(lIndivAlloc == NULL) {
					std::ostringstream lOSS;
					lOSS << "Individual object can't be read, ";
					lOSS << "it appears that its type is not given and that there is not ";
					lOSS << "valid concept allocator associated to it!";
					throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
				}
			} else {
				lIndivAlloc = castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndivTypeStr));
				if(lIndivAlloc == NULL) {
					std::ostringstream lOSS;
					lOSS << "Type '" << lIndivTypeStr << "' associated to individual object ";
					lOSS << "is not valid!";
					throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
				}
			}
			Individual::Handle lIndividual = castHandleT<Individual>(lIndivAlloc->allocate());

			// Prepare context to read that individual
			lContext->setIndividualIndex(0);
			lContext->setIndividualHandle(lIndividual);
			lIndividual->readWithContext(lChild, *lContext);

			// Get HistoryID from that individual
			HistoryID::Handle lHID = castHandleT<HistoryID>(lIndividual->getMember("HistoryID"));
			if(lHID == NULL) {
				throw Beagle_IOExceptionNodeM(*lChild, "individuals in History should have an ID!");
			}
			// The ID and the variation must name an entry of the traces read above.
			const unsigned int lID = lHID->getID();
			const unsigned int lVar = lHID->getVar();
			if((lID < mTracesFirst) || ((lID - mTracesFirst) >= mTraces.size()) ||
			   (lVar >= mTraces[lID - mTracesFirst]->size()) ||
			   ((*mTraces[lID - mTracesFirst])[lVar] == NULL)) {
				std::ostringstream lOSS;
				lOSS << "inconsistent history: the individual of ID " << lID << " (variation " << lVar;
				lOSS << ") has no entry among the " << mTraces.size() << " traces read (first ID ";
				lOSS << mTracesFirst << ")!";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			HistoryEntry::Handle lHistoryEntry = (*mTraces[lID - mTracesFirst])[lVar];
			lHistoryEntry->setIndividual(lIndividual);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers `hs.record.activated` and empties the record.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Registers `hs.record.activated` (Bool, default 1), then resets the first ID and
 *  the ID counter to 0 and drops every trace.
 */
void History::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eDetailed,
		"Initializing history component");
	{
		Register::Description lDescription(
			"Flag to activate history storage",
			"Bool",
			"1",
			"Flag to control the storage of History traces.  When set to zero, no traces are stored and hence memory consumption is minimized.  Note that history traces can still be found in the log file if the log level is greater than or equal to 'trace' (level 5).");
		mRecordActivated = castHandleT<Bool>(
			ioSystem.getRegister().insertEntry("hs.record.activated", new Bool(1), lDescription));
	}
	mTracesFirst = 0;
	mTracesCount = 0;
	mTraces.clear();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the record inside the `History` element.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the traces are indented; the individuals are never indented.
 *
 *  Writes the attributes `idfirst` and `idcounter`, every trace in ID order, then
 *  each stored copy of an individual, in the order of the traces and entries.
 */
void History::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.insertAttribute("idfirst", mTracesFirst);
	ioStreamer.insertAttribute("idcounter", mTracesCount);

	// Write the traces.
	for(unsigned int i = 0; i < mTraces.size(); ++i) {
		mTraces[i]->write(ioStreamer, inIndent);
	}

	// Write the individuals.
	for(unsigned int i = 0; i < mTraces.size(); ++i) {
		for(unsigned int j = 0; j < mTraces[i]->size(); ++j) {
			HistoryEntry::Handle lHistoryEntry = (*mTraces[i])[j];
			Individual::Handle   lIndividual = lHistoryEntry->getIndividual();
			if(lIndividual != NULL) lIndividual->write(ioStreamer, false);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Records an operation applied to an individual.
 *  \param ioContext Context of the operation: its deme index and generation are
 *    recorded, and its system gives the logger and the factory.
 *  \param inParents History pairs of the parents (empty for an initialization or
 *    an evaluation).
 *  \param inIndividual Individual after the operation; it must have a HistoryID
 *    member whose ID is not below getFirstID().
 *  \param inOpName Name of the operator, usually its getName().
 *  \param inAction Short name of the operation, such as "crossover" or "evaluation".
 *  \throw Beagle::RunTimeException If \p inIndividual is NULL, has no HistoryID
 *    member, or has an ID below getFirstID(); with `hs.record.activated` set, also
 *    if its ID is beyond the next one (first ID + number of traces), or its
 *    variation beyond the next one of its ID's trace.
 *
 *  Builds a one-entry Beagle::HistoryTrace for the individual's pair, with the
 *  deme index, the generation, the parents, the operator name and the action, and
 *  logs it at the trace level. If `hs.record.activated` is set, it is then stored
 *  as the \ref History group explains:
 *  - a new trace if the ID is the next one (first ID + number of traces);
 *  - otherwise a new entry if the variation is the next one of the ID's trace;
 *  - otherwise the operator name and the action are appended to the existing
 *    entry of that variation (the parents given are not recorded).
 *
 *  If the individual's fitness is NULL or invalid, a copy of the individual is
 *  attached to the stored entry of the pair (the new one, or in the third case
 *  the existing one, whose earlier copy it replaces). If the fitness is valid and
 *  the stored entry of the pair holds a copy without a valid fitness, a copy of
 *  the fitness is given to it.
 *
 *  IDs and variations are traced in the order they are allocated: a gap (an ID
 *  or a variation beyond the next one) is refused.
 */
void History::trace(Context&                      ioContext,
                    const std::vector<HistoryID>& inParents,
                    const Individual::Handle      inIndividual,
                    const std::string&            inOpName,
                    const std::string&            inAction)
{
	Beagle_StackTraceBeginM();

	// Check validity of individual given
	if(inIndividual == NULL) {
		throw Beagle_RunTimeExceptionM("Handle to individual should not be NULL!");
	}
	HistoryID::Handle lHID = castHandleT<HistoryID>(inIndividual->getMember("HistoryID"));
	if(lHID == NULL) {
		std::ostringstream lOSS;
		lOSS << "Individual passed to History::trace() has no history ID; ";
		lOSS << "consider History::allocateID().";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	if(lHID->getID() < mTracesFirst) {
		std::ostringstream lOSS;
		lOSS << "Individual passed to History::trace() has history ID less than the first possible ID. ";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}

	// Create history trace.
	HistoryTrace::Handle lHistoryTrace = new HistoryTrace();
	lHistoryTrace->setDemeID(ioContext.getDemeIndex());
	lHistoryTrace->setIndividualID(lHID->getID());

	// Create history entry.
	HistoryEntry::Handle lHistoryEntry = new HistoryEntry(inParents, inOpName, inAction);
	lHistoryEntry->setGeneration(ioContext.getGeneration());
	lHistoryEntry->setIndividualVar(lHID->getVar());

	// Add the entry to the trace.
	lHistoryTrace->push_back(lHistoryEntry);

	// Add entry to the records.
	if(mRecordActivated->getWrappedValue()) {
		unsigned int lHistoryId = lHID->getID();
		unsigned int lHistoryVar = lHID->getVar();

		// A new entry is made in the records only if the history id or variation
		// of the individual is new; otherwise the action and opname are added to
		// the existing entry for that individual.
		// IDs and variations are recorded in the order they are allocated.
		if(lHistoryId > mTraces.size() + mTracesFirst) {
			std::ostringstream lOSS;
			lOSS << "Individual passed to History::trace() has history ID " << lHistoryId;
			lOSS << ", beyond the next ID to record (" << (mTraces.size() + mTracesFirst) << ").";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		if((lHistoryId < mTraces.size() + mTracesFirst) &&
		   (lHistoryVar > (*mTraces[lHistoryId - mTracesFirst]).size())) {
			std::ostringstream lOSS;
			lOSS << "Individual passed to History::trace() has history variation " << lHistoryVar;
			lOSS << " of ID " << lHistoryId << ", beyond the next variation to record (";
			lOSS << (*mTraces[lHistoryId - mTracesFirst]).size() << ").";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		// Entry of the records that holds the operation.
		HistoryEntry::Handle lStoredEntry = lHistoryEntry;
		if(lHistoryId == mTraces.size() + mTracesFirst) {
			mTraces.push_back(lHistoryTrace);
		} else if(lHistoryVar == (*mTraces[lHistoryId - mTracesFirst]).size()) {
			(*mTraces[lHistoryId - mTracesFirst]).push_back(lHistoryEntry);
		} else {
			lStoredEntry = (*mTraces[lHistoryId - mTracesFirst])[lHistoryVar];
			lStoredEntry->addAction(inAction);
			lStoredEntry->addOpName(inOpName);
		}

		// Store a copy of the individual in the history records if the individual
		// allocator is set.  We need to store the individual only if it has been
		// modified from its first parent, and if so the fitness of the individual
		// will be invalid.  Later, when the individual has been evaluated and has
		// a valid fitness, we will update its fitness.
		const Factory& lFactory = ioContext.getSystem().getFactory();
		if((inIndividual->getFitness() == NULL) || (inIndividual->getFitness()->isValid() == false)) {
			std::string               lIndividualType = inIndividual->getType();
			Individual::Alloc::Handle lIndividualAlloc =
				castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndividualType));
			Individual::Handle lCopyIndiv = castHandleT<Individual>(lIndividualAlloc->allocate());
			lCopyIndiv->copy(*inIndividual, ioContext.getSystem());
			lStoredEntry->setIndividual(lCopyIndiv);
		} else {
			Individual::Handle lIndividual = (*mTraces[lHistoryId - mTracesFirst])[lHistoryVar]->getIndividual();
			if((lIndividual != NULL) && ((lIndividual->getFitness() == NULL) || (lIndividual->getFitness()->isValid() == false))) {
				std::string            lFitnessType = inIndividual->getFitness()->getType();
				Fitness::Alloc::Handle lFitnessAlloc =
					castHandleT<Fitness::Alloc>(lFactory.getAllocator(lFitnessType));
				Fitness::Handle lCopyFitness = castHandleT<Fitness>(lFitnessAlloc->allocate());
				lCopyFitness->copy(*inIndividual->getFitness(), ioContext.getSystem());
				lIndividual->setFitness(lCopyFitness);
			}
		}
	}

	// Log trace.
	Beagle_LogTraceM(ioContext.getSystem().getLogger(), *lHistoryTrace);

	Beagle_StackTraceEndM();
}
