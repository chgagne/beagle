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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Island/TransportReceiveOp.cpp
 *  \brief  Source code of class Island::TransportReceiveOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

#include <algorithm>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

using namespace Beagle;


/*!
 *  \brief Constructs the operator, with a Beagle::EC::SelectRandomOp as replacement operator.
 *  \param inCommsName Name of the Communications component; can be set by the attribute `comms`.
 *  \param inTransCompName Name of the TransportComponent.
 *  \param inName Name of the operator, used as its XML tag and as the
 *    recipient name of its messages.
 */
Island::TransportReceiveOp::TransportReceiveOp(const std::string& inCommsName,
                                               const std::string& inTransCompName,
                                               const std::string& inName) :
	Operator(inName),
	mReplacementOp(new EC::SelectRandomOp),
	mCommsName(inCommsName),
	mTransCompName(inTransCompName)
{ }


/*!
 *  \brief Constructs the operator with a given replacement operator.
 *  \param inReplacementOp Replacement operator; used only if `ec.transport.replaceop` is true.
 *  \param inCommsName Name of the Communications component; can be set by the attribute `comms`.
 *  \param inTransCompName Name of the TransportComponent.
 *  \param inName Name of the operator, used as its XML tag and as the
 *    recipient name of its messages.
 */
Island::TransportReceiveOp::TransportReceiveOp(EC::SelectionOp::Handle inReplacementOp,
                                               const std::string&      inCommsName,
                                               const std::string&      inTransCompName,
                                               const std::string&      inName) :
	Operator(inName),
	mReplacementOp(inReplacementOp),
	mCommsName(inCommsName),
	mTransCompName(inTransCompName)
{ }


/*!
 *  \brief Destructs the operator.
 */
Island::TransportReceiveOp::~TransportReceiveOp()
{ }


/*!
 *  \brief Adds an island to receive from in synchronous mode, after the others.
 *  \param inAddress Address of the island; checked by init().
 */
void Island::TransportReceiveOp::addReceiveFrom(const std::string& inAddress)
{
	mReceiveFrom.push_back(inAddress);
}


/*!
 *  \brief Registers the parameters listed in the class description and those of the replacement operator.
 *  \param ioSystem Evolutionary system.
 */
void Island::TransportReceiveOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Operator::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Interval between each transport receive, in number of generations. ";
		lOSS << "An interval of 0 disables receive.";
		Register::Description lDescription(
			"Interval between receive transportations",
			"UInt",
			"1",
			lOSS.str());
		mTransportInterval = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.transport.recvinterval", new UInt(1), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Maximum proportion of the deme to replace by immigrants at each receive (rounded, ";
		lOSS << "at least one individual if not 0). The best immigrants are kept; the others are discarded.";
		Register::Description lDescription(
			"Maximum proportion of the population to replace",
			"Double",
			"0.20",
			lOSS.str());
		mMaxReplace = castHandleT<Double>(ioSystem.getRegister().insertEntry("ec.transport.maxreplace",
		                                                                     new Double(0.20),
		                                                                     lDescription));
	}
	{
		Register::Description lDescription(
			"Flag for use of replacement selection operator",
			"Bool",
			"0",
			std::string("Flag for use of the replacement selection operator (attribute 'replace' of ") +
				"the receive operator) to choose the individuals replaced by immigrants that did not get " +
				"the slot of a sent individual.");
		mUseReplaceOp = castHandleT<Bool>(ioSystem.getRegister().insertEntry("ec.transport.replaceop",
		                                                                     new Bool(false),
		                                                                     lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Flag to indicate if incoming individuals should replace sent individuals.  "
		     << "If both this and 'ec.transport.replaceop' are set, then sent individuals are replaced "
		     << "first and any unplaced individuals will replace those selected by the replacement selection "
		     << "operator.  If this is set and 'ec.transport.replaceop' is not set then unplaced individuals "
		     << "will be discarded.";
		Register::Description lDescription(
			"Flag for incoming individuals to replace sent individuals",
			"Bool",
			"1",
			lOSS.str());
		mReplaceSent = castHandleT<Bool>(ioSystem.getRegister().insertEntry("ec.transport.replacesent",
		                                                                    new Bool(true),
		                                                                    lDescription));
	}
	mSync = Communications::registerSyncParam(ioSystem);
	if(mReplacementOp != NULL) mReplacementOp->registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the operator and its replacement operator.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException If the Communications component is missing,
 *    if it does not know a `ReceiveFrom` island, or in synchronous mode if
 *    `ec.transport.sendinterval` (when registered) differs from
 *    `ec.transport.recvinterval`.
 *
 *  Puts the operator's name on the do-not-purge list of the Communications
 *  component, and initializes the replacement operator (registering its
 *  parameters again, in case it was read after registerParams()). In
 *  synchronous mode, logs a warning if there is no `ReceiveFrom` island.
 */
void Island::TransportReceiveOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Operator::init(ioSystem);
	Communications::Handle lComms = Communications::find(ioSystem, mCommsName, getName());
	lComms->doNotPurge(getName());
	// A misspelled island would otherwise be waited for until the timeout.
	for(unsigned int i = 0; i < mReceiveFrom.size(); ++i) {
		if(!lComms->haveAddress(mReceiveFrom[i])) {
			throw Beagle_RunTimeExceptionM(std::string("'") + getName() + "' of island '" + lComms->getAddress() +
			                               "' receives from island '" + mReceiveFrom[i] + "', which its "
			                                                                              "Communications component '" +
			                               mCommsName + "' does not know!");
		}
	}
	if(mReplacementOp != NULL) {
		mReplacementOp->registerParams(ioSystem);
		mReplacementOp->init(ioSystem);
	}
	if(mSync->getWrappedValue()) {
		Register& lRegister = ioSystem.getRegister();
		if(lRegister.isRegistered("ec.transport.sendinterval")) {
			const unsigned int lSendInterval =
				castHandleT<UInt>(lRegister.getEntry("ec.transport.sendinterval"))->getWrappedValue();
			const unsigned int lRecvInterval = mTransportInterval->getWrappedValue();
			if(lSendInterval != lRecvInterval) {
				std::ostringstream lOSS;
				lOSS << "Synchronous migration (ec.transport.sync) requires ec.transport.sendinterval (";
				lOSS << lSendInterval << ") to equal ec.transport.recvinterval (" << lRecvInterval;
				lOSS << ") on every island";
				throw Beagle_RunTimeExceptionM(lOSS.str());
			}
		}
		if(mReceiveFrom.empty()) {
			Beagle_LogBasicM(
				ioSystem.getLogger(),
				std::string("WARNING: '") + getName() + "' is in synchronous mode (ec.transport.sync) "
														"but has no <ReceiveFrom> island: it will receive nothing");
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Receives immigrants and puts them into the deme, at the migration generations.
 *  \param ioDeme Deme that receives the immigrants.
 *  \param ioContext Evolutionary context; its generation, deme index and randomizer are used.
 *  \throw Beagle::RunTimeException If the System has no such Communications
 *    component, if a synchronous receive times out, or if a stamp does not
 *    match (see the class description).
 *  \throw Beagle::ValidationException If `ec.transport.maxreplace` is negative
 *    (or NaN), at a migration generation.
 *
 *  See "Algorithm" in the class description. The context's selection index
 *  is restored after the replacement operator's selection.
 */
void Island::TransportReceiveOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	const unsigned int lTransportInterval = mTransportInterval->getWrappedValue();
	if((lTransportInterval == 0) ||
	   (ioContext.getGeneration() == 0) ||
	   (ioContext.getGeneration() % lTransportInterval) != 0) {
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			std::string("Transport interval is set to ") + uint2str(lTransportInterval) + " generations for '" +
				getName() + "'.  Skipping this " + uint2ordinal(ioContext.getGeneration()) + " generation");
		return;
	}

	// The messages are taken even with a zero maxreplace, and then discarded:
	// in synchronous mode those of this step must be taken, and in asynchronous
	// mode nothing else removes them (the operator is on the do-not-purge list).
	const double lMaxReplaceProp = mMaxReplace->getWrappedValue();
	Beagle_ValidateParameterM(lMaxReplaceProp >= 0.0, "ec.transport.maxreplace", "negative");

	Individual::Bag lBag;
	receive(lBag, ioContext);
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Received ") + uint2str((unsigned int)lBag.size()) + " individuals");
	if(lBag.empty()) return;
	if((lMaxReplaceProp == 0.0) || ioDeme.empty()) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Transportation complete; 0 individuals incorporated into deme; ") +
				uint2str((unsigned int)lBag.size()) + " individuals discarded");
		return;
	}

	// Number of individuals to replace: at most the number received.
	unsigned int lMaxReplace = (unsigned int)(lMaxReplaceProp * double(ioDeme.size()) + 0.5);
	if(lMaxReplace == 0) lMaxReplace = 1;
	const unsigned int lNumberToReplace = std::min((unsigned int)lBag.size(), lMaxReplace);
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("The maximum number of individuals to replace is ") + uint2str(lMaxReplace) +
			"; replacing up to " + uint2str(lNumberToReplace) + " individuals");

	if(!(mReplaceSent->getWrappedValue() || mUseReplaceOp->getWrappedValue())) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			std::string("Warning!  No individuals will be replaced in TransportReceiveOp because both ") +
				"'ec.transport.replaceop' and 'ec.transport.replacesent' are set to false");
	}

	// Slots of the sent individuals first (oldest first). Each slot is used
	// once: an index recorded twice (emigrants selected with replacement), or
	// out of the deme, is skipped.
	std::vector<unsigned int> lIndices;
	std::vector<bool>         lTaken(ioDeme.size(), false);
	if(mReplaceSent->getWrappedValue()) {
		TransportComponent::Handle lTransComp =
			castHandleT<TransportComponent>(ioContext.getSystem().getComponent(mTransCompName));
		std::vector<unsigned int> lSent;
		lTransComp->getIndices(lNumberToReplace, lSent, ioContext.getDemeIndex());
		for(unsigned int i = 0; i < lSent.size(); ++i) {
			if((lSent[i] < ioDeme.size()) && !lTaken[lSent[i]]) {
				lTaken[lSent[i]] = true;
				lIndices.push_back(lSent[i]);
			}
		}
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			std::string("Obtained ") + uint2str((unsigned int)lIndices.size()) + " indices from transport component");
	}

	// Then individuals chosen by the replacement operator, for the rest
	if(mUseReplaceOp->getWrappedValue() && (lIndices.size() < lNumberToReplace)) {
		const unsigned int lNumberToSelect = lNumberToReplace - (unsigned int)lIndices.size();
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			std::string("Selecting (with '") + mReplacementOp->getName() + "') " +
				uint2str(lNumberToSelect) + " individuals from the " +
				uint2ordinal(ioContext.getDemeIndex() + 1) + " deme to be replaced by incoming individuals");
		std::vector<unsigned int> lIndices2;
		const unsigned int        lOldSelectionIndex = ioContext.getSelectionIndex();
		ioContext.setSelectionIndex(0);
		mReplacementOp->selectManyIndividuals(lNumberToSelect, ioDeme, ioContext, lIndices2);
		ioContext.setSelectionIndex(lOldSelectionIndex);
		const unsigned int lNumberSelected = std::accumulate(lIndices2.begin(), lIndices2.end(), 0u);
		mReplacementOp->convertToList(lNumberSelected, lIndices2);
		Beagle::randomShuffle(lIndices2.begin(), lIndices2.end(), ioContext.getSystem().getRandomizer());
		// Picks of a slot already taken (or picked twice) are dropped, not
		// re-selected: fewer individuals may then be replaced.
		unsigned int lAdded = 0;
		for(unsigned int i = 0; (i < lIndices2.size()) && (lAdded < lNumberToSelect); ++i) {
			if((lIndices2[i] < ioDeme.size()) && !lTaken[lIndices2[i]]) {
				lTaken[lIndices2[i]] = true;
				lIndices.push_back(lIndices2[i]);
				++lAdded;
			}
		}
		if(lAdded < lNumberToSelect) {
			Beagle_LogDetailedM(
				ioContext.getSystem().getLogger(),
				std::string("'") + mReplacementOp->getName() + "' picked " + uint2str(lNumberToSelect - lAdded) +
					" slots already taken; they are not replaced");
		}
	}
	Beagle_AssertM(lIndices.size() <= lBag.size());

	// The best immigrant goes into the first slot, and so on
	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));
	for(unsigned int i = 0; i < lIndices.size(); i++) {
		const unsigned int lReplaceIndex = lIndices[i];
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Replacing ") + uint2ordinal(lReplaceIndex + 1) + " individual");
		ioDeme[lReplaceIndex]->copy(*lBag[i], ioContext.getSystem());
		ioDeme[lReplaceIndex]->getFitness()->setInvalid();
		if(lHistory != NULL) {
			lHistory->allocateNewID(*(ioDeme[lReplaceIndex]));
			lHistory->trace(ioContext, std::vector<HistoryID>(), ioDeme[lReplaceIndex], getName(), "migration");
		}
	}
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Transportation complete; ") +
			uint2str((unsigned int)lIndices.size()) + " individuals incorporated into deme; " +
			uint2str((unsigned int)(lBag.size() - lIndices.size())) + " individuals discarded");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator: the attributes `comms` and `replace`, and the `ReceiveFrom` children.
 *  \param inIter XML node of the operator.
 *  \param ioSystem Evolutionary system; its Factory allocates the replacement operator.
 *  \throw Beagle::RunTimeException If the operator named by `replace` is not in the Factory.
 *  \throw Beagle::IOException If a `ReceiveFrom` child has no `address` attribute.
 *
 *  The `ReceiveFrom` children read replace the list held before. The
 *  replacement operator is named with the Factory's resolved name.
 */
void Island::TransportReceiveOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Operator::readWithSystem(inIter, ioSystem);
	if(inIter->isDefined("comms")) {
		mCommsName = inIter->getAttribute("comms");
	}
	if(inIter->isDefined("replace")) {
		const std::string       lReplaceOpName = inIter->getAttribute("replace");
		Operator::Alloc::Handle lReplaceOpAlloc =
			castHandleT<Operator::Alloc>(ioSystem.getFactory().getAllocator(lReplaceOpName));
		if(lReplaceOpAlloc == NULL) {
			std::ostringstream lOSS;
			lOSS << "Operator '" << lReplaceOpName << "' not found in factory!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		mReplacementOp = castHandleT<EC::SelectionOp>(lReplaceOpAlloc->allocate());
		mReplacementOp->setName(ioSystem.getFactory().resolveTypeName(lReplaceOpName));
	}
	mReceiveFrom.clear();
	for(Beagle::XML::ConstIterator lItr = inIter->getFirstChild(); lItr; ++lItr) {
		if((lItr->getType() == Beagle::XML::eData) && (lItr->getValue() == "ReceiveFrom")) {
			if(!lItr->isDefined("address")) {
				throw Beagle_IOExceptionNodeM(*lItr,
				                              std::string("attribute 'address' of tag <ReceiveFrom> expected for operator '") +
				                                  getName() + "'");
			}
			addReceiveFrom(lItr->getAttribute("address"));
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Parses a received bag of individuals and appends its individuals to a bag.
 *  \param inMessage Body of the message (a serialized Individual::Bag), without stamp.
 *  \param inSender Address of the sender (names the XML source in parse errors).
 *  \param ioIndividuals Bag to append to.
 *  \param ioContext Evolutionary context; used to read the individuals.
 *
 *  A body with no XML element (an empty message) adds nothing.
 */
void Island::TransportReceiveOp::readBag(const std::string& inMessage,
                                         const std::string& inSender,
                                         Individual::Bag&   ioIndividuals,
                                         Context&           ioContext) const
{
	Beagle_StackTraceBeginM();
	std::istringstream         lISS(inMessage);
	Beagle::XML::Document      lParser(lISS, std::string("message from island '") + inSender + "'");
	Beagle::XML::ConstIterator lNode = lParser.getFirstDataTag();
	if(!lNode) return;
	Individual::Bag lIndividuals;
	lIndividuals.readWithContext(lNode, ioContext);
	ioIndividuals.insert(ioIndividuals.end(), lIndividuals.begin(), lIndividuals.end());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks the stamp of a synchronous message and returns its body.
 *  \param inMessage Message received (stamped by the sender).
 *  \param inSender Island that sent it.
 *  \param inComms Communications component (for this island's name).
 *  \param outBody Body of the message.
 *  \param ioContext Evolutionary context (generation and deme of this island).
 *  \throw Beagle::RunTimeException If the message has no stamp, if a migration
 *    message is not from this generation and deme, or if a "Terminate" does
 *    not take the place of the message expected now.
 *
 *  The rule is in "Stamp check" in the class description. A "Terminate"
 *  stamped with this island's own generation and deme takes the place of
 *  the migration message of the same step, which follows it and is no
 *  longer read. The number of demes is the size of the context's vivarium
 *  (1 if the context has none).
 */
void Island::TransportReceiveOp::checkStamp(const std::string&    inMessage,
                                            const std::string&    inSender,
                                            const Communications& inComms,
                                            std::string&          outBody,
                                            Context&              ioContext) const
{
	Beagle_StackTraceBeginM();
	const unsigned int lGeneration = ioContext.getGeneration();
	const unsigned int lDeme = ioContext.getDemeIndex();
	unsigned int       lSentGeneration = 0, lSentDeme = 0;
	if(!Communications::unstampMessage(inMessage, lSentGeneration, lSentDeme, outBody)) {
		std::ostringstream lOSS;
		lOSS << "island '" << inComms.getAddress() << "' (generation " << lGeneration << ", deme " << lDeme;
		lOSS << ") received from island '" << inSender << "' a message without a generation/deme stamp: ";
		lOSS << "synchronous migration (ec.transport.sync) needs the same ec.transport.sync on every island!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	unsigned int lExpectedGeneration = lSentGeneration;
	unsigned int lExpectedDeme = lSentDeme;
	// A Terminate from this generation and deme is accepted too: with
	// TermSendOp before TransportSendOp in the sender's main loop, it comes
	// before the sender's migration message of the same step.
	if((outBody == "Terminate") && !((lSentGeneration == lGeneration) && (lSentDeme == lDeme))) {
		// The message the sender would have sent next.
		const unsigned int lInterval = mTransportInterval->getWrappedValue();
		const unsigned int lDemes =
			(ioContext.getVivariumHandle() == NULL) ? 1 : (unsigned int)ioContext.getVivarium().size();
		if((lSentGeneration > 0) && ((lSentGeneration % lInterval) == 0) && ((lSentDeme + 1) < lDemes)) {
			lExpectedDeme = lSentDeme + 1;
		} else {
			lExpectedGeneration = (lSentGeneration / lInterval + 1) * lInterval;
			lExpectedDeme = 0;
		}
	}
	if((lExpectedGeneration != lGeneration) || (lExpectedDeme != lDeme)) {
		std::ostringstream lOSS;
		lOSS << "synchronous migration (ec.transport.sync) is out of step: island '" << inComms.getAddress();
		lOSS << "' at generation " << lGeneration << ", deme " << lDeme << " received from island '";
		lOSS << inSender << "' ";
		if(outBody == "Terminate") {
			lOSS << "a Terminate sent at generation " << lSentGeneration << ", deme " << lSentDeme;
			lOSS << ", which takes the place of the message for generation " << lExpectedGeneration;
			lOSS << ", deme " << lExpectedDeme;
		} else {
			lOSS << "the message of generation " << lSentGeneration << ", deme " << lSentDeme;
		}
		lOSS << ". Every island must have the same number of demes (ec.pop.size) and the same ";
		lOSS << "migration interval (ec.transport.sendinterval, ec.transport.recvinterval)!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Receives the immigrants of this step through the Communications component.
 *  \param outIndividuals Received individuals, best first (the bag is cleared first).
 *  \param ioContext Evolutionary context.
 *  \throw Beagle::RunTimeException If the System has no such Communications
 *    component, if a synchronous receive times out, or if a stamp does not match.
 *
 *  Synchronous mode: one message from each `ReceiveFrom` island that is not
 *  known to have stopped, in the `ReceiveFrom` order. Asynchronous mode: every
 *  queued message for this operator. A "Terminate" body (or, in synchronous
 *  mode, a transport that reports that the island can send no more) marks
 *  the sender as stopped. Each message is read into its own bag, then
 *  appended; the whole is sorted best first with a stable sort
 *  (Beagle::IsMorePointerPredicate).
 */
void Island::TransportReceiveOp::receive(Individual::Bag& outIndividuals, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	outIndividuals.clear();
	Communications::Handle lComms = Communications::find(ioContext.getSystem(), mCommsName, getName());

	if(mSync->getWrappedValue()) {
		for(unsigned int i = 0; i < mReceiveFrom.size(); ++i) {
			const std::string& lFrom = mReceiveFrom[i];
			if(lComms->isStopped(lFrom)) continue;
			std::string lMessage;
			std::string lBody;
			const bool  lReceived = lComms->receiveFrom(lFrom, getName(), lMessage, ioContext);
			if(lReceived) checkStamp(lMessage, lFrom, *lComms, lBody, ioContext);
			if(!lReceived || (lBody == "Terminate")) {
				Beagle_LogInfoM(
					ioContext.getSystem().getLogger(),
					std::string("Island '") + lFrom + "' has stopped; no longer waiting for it");
				lComms->setStopped(lFrom);
				continue;
			}
			readBag(lBody, lFrom, outIndividuals, ioContext);
		}
	} else {
		Communications::Message lMessage;
		while(lComms->getNextMessage(getName(), lMessage, ioContext)) {
			if(lMessage.mBody == "Terminate") {
				Beagle_LogInfoM(
					ioContext.getSystem().getLogger(),
					std::string("Island '") + lMessage.mSender + "' has stopped");
				lComms->setStopped(lMessage.mSender);
				continue;
			}
			readBag(lMessage.mBody, lMessage.mSender, outIndividuals, ioContext);
		}
	}

	std::stable_sort(outIndividuals.begin(), outIndividuals.end(), IsMorePointerPredicate());
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Received a total of ") + uint2str((unsigned int)outIndividuals.size()) + " individuals");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator into an XML stream.
 *  \param ioStreamer XML stream in which the operator is written.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Writes the attribute `comms`, the attribute `replace` (if there is a
 *  replacement operator) and the `ReceiveFrom` children.
 */
void Island::TransportReceiveOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("comms", mCommsName);
	if(mReplacementOp != NULL) {
		ioStreamer.insertAttribute("replace", mReplacementOp->getName());
	}
	for(unsigned int i = 0; i < mReceiveFrom.size(); ++i) {
		ioStreamer.openTag("ReceiveFrom", inIndent);
		ioStreamer.insertAttribute("address", mReceiveFrom[i]);
		ioStreamer.closeTag();
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
