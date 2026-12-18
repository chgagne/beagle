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
 *  \file   Beagle/Island/Communications.cpp
 *  \brief  Source code of class Island::Communications.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

#include <sstream>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs the component, with an empty and not yet valid local queue.
 *  \param inName Name of the component; the island operators look for
 *    "Island-Communications" unless their `comms` attribute says otherwise.
 */
Island::Communications::Communications(const std::string& inName) :
	Component(inName),
	mMessageQueueValid(false)
{ }


/*!
 *  \brief Returns the Communications component of a System.
 *  \param ioSystem Evolutionary system.
 *  \param inName Name of the component.
 *  \param inUser Name of the operator that needs it (for the error message).
 *  \return Handle to the component; never NULL.
 *  \throw Beagle::RunTimeException If the System has no component of that
 *    name, or if it is not a Communications.
 */
Island::Communications::Handle Island::Communications::find(System&            ioSystem,
                                                            const std::string& inName,
                                                            const std::string& inUser)
{
	Beagle_StackTraceBeginM();
	Component::Handle lComponent = ioSystem.haveComponent(inName);
	if((lComponent == NULL) || (dynamic_cast<Communications*>(lComponent.getPointer()) == NULL)) {
		throw Beagle_RunTimeExceptionM(std::string("island-model operator '") + inUser +
		                               "' found no Communications component named '" + inName +
		                               "' in its System: add a transport (an Island::Communications) "
		                               "to the System (System::addComponent) before initializing the evolver!");
	}
	return castHandleT<Communications>(lComponent);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Puts the stamp of a synchronous message before its body.
 *  \param inGeneration Generation of the sender.
 *  \param inDeme Deme index of the sender.
 *  \param inBody Body of the message.
 *  \return The generation and deme in decimal, separated by a slash, then a
 *    newline and the body; for example "12/0\n" followed by the body.
 *
 *  See "Stamps of synchronous messages" in the class description.
 */
std::string Island::Communications::stampMessage(unsigned int       inGeneration,
                                                 unsigned int       inDeme,
                                                 const std::string& inBody)
{
	return std::to_string(inGeneration) + "/" + std::to_string(inDeme) + "\n" + inBody;
}


/*!
 *  \brief Reads the stamp of a synchronous message and returns its body.
 *  \param inMessage Message, as made by stampMessage().
 *  \param outGeneration Generation of the sender.
 *  \param outDeme Deme index of the sender.
 *  \param outBody Body of the message, without the stamp.
 *  \return False if the message does not start with a stamp (the outputs are then unchanged).
 *
 *  A stamp is a first line of at most 32 characters holding two unsigned
 *  decimal numbers separated by a slash, each at least one digit and no
 *  larger than \f$2^{32}-1\f$; anything else (an asynchronous message, a
 *  signed or empty number) is not a stamp.
 */
bool Island::Communications::unstampMessage(const std::string& inMessage,
                                            unsigned int&      outGeneration,
                                            unsigned int&      outDeme,
                                            std::string&       outBody)
{
	const std::string::size_type lEnd = inMessage.find('\n');
	if((lEnd == std::string::npos) || (lEnd > 32)) return false;
	const std::string::size_type lSlash = inMessage.find('/');
	if((lSlash == 0) || (lSlash >= lEnd - 1)) return false;
	unsigned long                lValues[2] = {0, 0};
	const std::string::size_type lBegin[2] = {0, lSlash + 1};
	const std::string::size_type lStop[2] = {lSlash, lEnd};
	for(unsigned int i = 0; i < 2; ++i) {
		for(std::string::size_type j = lBegin[i]; j < lStop[i]; ++j) {
			const char lChar = inMessage[j];
			if((lChar < '0') || (lChar > '9')) return false;
			lValues[i] = lValues[i] * 10 + (unsigned long)(lChar - '0');
			if(lValues[i] > 0xFFFFFFFFul) return false;
		}
	}
	outGeneration = (unsigned int)lValues[0];
	outDeme = (unsigned int)lValues[1];
	outBody = inMessage.substr(lEnd + 1);
	return true;
}


/*!
 *  \brief Records an island that a TransportSendOp of this island sends to.
 *  \param inAddress Island name.
 *
 *  Called by TransportSendOp::init() for each of its `SendTo` islands.
 *
 *  TermSendOp checks at init, in synchronous migration, that it sends to
 *  every island recorded (a neighbour would otherwise wait for a message
 *  that never comes after this island stops).
 */
void Island::Communications::addTransportSendTo(const std::string& inAddress)
{
	mTransportSendTo.insert(inAddress);
}


/*!
 *  \brief Registers `ec.transport.sync` (Bool, default 1), or takes the existing entry.
 *  \param ioSystem Evolutionary system.
 *  \return Handle to the parameter.
 *
 *  Static, so that every island operator registers and shares the same entry
 *  whatever the order of their registerParams().
 */
Bool::Handle Island::Communications::registerSyncParam(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	std::ostringstream lOSS;
	lOSS << "Synchronous migration between islands. If true, at each receive step an island ";
	lOSS << "waits for exactly one message from each island of its ReceiveFrom list, and ";
	lOSS << "processes them in that order, so that seeded runs are reproducible; each send step ";
	lOSS << "sends exactly one message to each SendTo island, possibly with no individual. ";
	lOSS << "Requires ec.transport.sendinterval equal to ec.transport.recvinterval on every island. ";
	lOSS << "If false, an island takes whatever messages have arrived.";
	Register::Description lDescription(
		"Synchronous migration",
		"Bool",
		"1",
		lOSS.str());
	return castHandleT<Bool>(
		ioSystem.getRegister().insertEntry("ec.transport.sync", new Bool(true), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers `ec.transport.timeout` (Double, seconds, default 60), or takes the existing entry.
 *  \param ioSystem Evolutionary system.
 *  \return Handle to the parameter.
 */
Double::Handle Island::Communications::registerTimeoutParam(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Register::Description lDescription(
		"Migration wait timeout",
		"Double",
		"60",
		"In synchronous migration, the longest wait, in seconds, for the next message of a "
		"neighbour, counted from the start of the wait; the run stops with an error when it is "
		"exceeded. In a cycle of N islands an island can lag its successor by up to N-1 "
		"migration intervals, so the timeout must exceed the time the slowest islands take for "
		"that many generations. With the MPI transport, also the longest time with nothing "
		"arriving while closing (waiting for the other islands' goodbyes); the same bound "
		"applies. Must be greater than 0 in synchronous migration and with the MPI transport.");
	return castHandleT<Double>(
		ioSystem.getRegister().insertEntry("ec.transport.timeout", new Double(60.0), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers `ec.transport.sync` and `ec.transport.timeout`.
 *  \param ioSystem Evolutionary system.
 */
void Island::Communications::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Component::registerParams(ioSystem);
	mSync = registerSyncParam(ioSystem);
	mTimeout = registerTimeoutParam(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the component and checks the timeout.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException In synchronous migration, if
 *    `ec.transport.timeout` is not greater than 0.
 */
void Island::Communications::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Component::init(ioSystem);
	if(isSync()) checkTimeout("synchronous migration (ec.transport.sync) waits for each message");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Throws if `ec.transport.timeout` is not greater than 0.
 *  \param inWhy Why the transport needs a positive timeout (for the message).
 *  \throw Beagle::RunTimeException If it is not (a NaN is not either).
 */
void Island::Communications::checkTimeout(const std::string& inWhy) const
{
	Beagle_StackTraceBeginM();
	const double lTimeout = getTimeout();
	if(!(lTimeout > 0.0)) {
		std::ostringstream lOSS;
		lOSS << "island '" << getAddress() << "': ec.transport.timeout is " << lTimeout;
		lOSS << ", but " << inWhy << ": give the longest wait, in seconds, for another island ";
		lOSS << "(greater than 0, and larger than the time an island can lag its successor, up to ";
		lOSS << "N-1 migration intervals in a cycle of N islands)!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether migration is synchronous (`ec.transport.sync`).
 *  \return The parameter's value, or the default (true) before registerParams().
 */
bool Island::Communications::isSync() const
{
	return (mSync == NULL) ? true : mSync->getWrappedValue();
}


/*!
 *  \brief Returns the longest wait of waitForMessage() (`ec.transport.timeout`).
 *  \return The timeout in seconds, or the default (60) before registerParams().
 */
double Island::Communications::getTimeout() const
{
	return (mTimeout == NULL) ? 60.0 : mTimeout->getWrappedValue();
}


/*!
 *  \brief Puts a recipient on the do-not-purge list (once).
 *  \param inRecipient Name of the recipient.
 *
 *  The messages of the recipients on this list stay in the local queue when
 *  getMessages() purges it, until they are taken; purgeMessages(..., true)
 *  deletes them too.
 */
void Island::Communications::doNotPurge(const std::string& inRecipient)
{
	for(DoNotPurgeListType::const_iterator lItr = mDoNotPurgeList.begin();
	    lItr != mDoNotPurgeList.end(); ++lItr) {
		if(*lItr == inRecipient) return;
	}
	mDoNotPurgeList.push_back(inRecipient);
}


/*!
 *  \brief Deletes the queued messages whose recipient is not on the do-not-purge list.
 *  \param ioContext Evolutionary context.
 *  \param inPurgeEverything If true, first takes every message the transport
 *    has received (getMessageQueue()) and marks the queue as valid, then
 *    deletes every message, including those of the do-not-purge list.
 *
 *  Each deleted message is logged at the detailed level. No operator of the
 *  library calls it with \p inPurgeEverything true; a program can, to empty
 *  the transport.
 */
void Island::Communications::purgeMessages(Beagle::Context& ioContext,
                                           bool             inPurgeEverything)
{
	Beagle_StackTraceBeginM();
	if(inPurgeEverything) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Getting messages for complete purge");
		getMessageQueue(mMessageQueue);
		mMessageQueueValid = true;
	}

	// Loop through messages deleting those that aren't in the do-not-purge list
	const unsigned int     lSizeBefore = (unsigned int)mMessageQueue.size();
	MessageQueue::iterator lMsgItr = mMessageQueue.begin();
	while(lMsgItr != mMessageQueue.end()) {
		bool lPurge = true;
		if(!inPurgeEverything) {
			for(DoNotPurgeListType::const_iterator lPurgeItr = mDoNotPurgeList.begin();
			    lPurgeItr != mDoNotPurgeList.end();
			    ++lPurgeItr) {
				if(*lPurgeItr == lMsgItr->mRecipient) {
					lPurge = false;
					break;
				}
			}
		}
		if(lPurge) {
			Beagle_LogDetailedM(
				ioContext.getSystem().getLogger(),
				std::string("Purging uncleared message: ") +
					"Sender: '" + lMsgItr->mSender +
					"' Recipient: '" + lMsgItr->mRecipient +
					"' Message: '" + lMsgItr->mBody + "'");
			lMsgItr = mMessageQueue.erase(lMsgItr);
		} else {
			++lMsgItr;
		}
	}
	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		uint2str(lSizeBefore - (unsigned int)mMessageQueue.size()) + (" messages were purged; ") +
			uint2str((unsigned int)mMessageQueue.size()) + " messages remain");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Purges the local queue and appends the newly received messages to it.
 *  \param ioContext Evolutionary context of the operation.
 *
 *  Calls purgeMessages() if the queue is not empty, then getMessageQueue(),
 *  and marks the queue as valid. The messages of the do-not-purge recipients
 *  stay in the queue, before the new ones. Called by CommunicationsOp.
 */
void Island::Communications::getMessages(Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(!mMessageQueue.empty()) {
		Beagle_LogDetailedM(
			ioContext.getSystem().getLogger(),
			std::string("There are ") + uint2str((unsigned int)mMessageQueue.size()) +
				" messages that have not been taken; those of recipients not on the do-not-purge list are deleted");
		purgeMessages(ioContext);
	}
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Getting messages");
	getMessageQueue(mMessageQueue);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("There are now ") + uint2str((unsigned int)mMessageQueue.size()) + " messages in the queue");
	mMessageQueueValid = true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Takes the oldest queued message for a recipient, from any sender.
 *  \param inRecipient Recipient whose message is wanted.
 *  \param outMessage The message found, if this method returned true.
 *  \param ioContext Evolutionary context of the operation.
 *  \return True if a message was found and removed from the queue; false if
 *    there is none, or if the queue is not valid yet (then with a warning
 *    at the basic log level).
 *
 *  Only the local queue is searched; it is filled by getMessages().
 */
bool Island::Communications::getNextMessage(const std::string& inRecipient,
                                            Message&           outMessage,
                                            Beagle::Context&   ioContext)
{
	Beagle_StackTraceBeginM();
	if(!mMessageQueueValid) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			"WARNING: In Communications component: Message queue is not valid.  Consider either inserting the operator 'Island-CommunicationsOp' or calling Communications::getMessages()");
		return false;
	}
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Searching for message for recipient '") + inRecipient + "' among " +
			uint2str((unsigned int)mMessageQueue.size()) + " queued messages");
	for(MessageQueue::iterator lItr = mMessageQueue.begin();
	    lItr != mMessageQueue.end();
	    ++lItr) {
		if(lItr->mRecipient == inRecipient) {
			outMessage = *lItr;
			mMessageQueue.erase(lItr);
			return true;
		}
	}
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Takes the body of the oldest queued message for a recipient.
 *  \param inRecipient Recipient whose message is wanted.
 *  \param outMessage Body of the message found, if this method returned true.
 *  \param ioContext Evolutionary context of the operation.
 *  \return True if a message was found, false otherwise.
 *
 *  Same as the other getNextMessage(), without the sender.
 */
bool Island::Communications::getNextMessage(const std::string& inRecipient,
                                            std::string&       outMessage,
                                            Beagle::Context&   ioContext)
{
	Beagle_StackTraceBeginM();
	Message lMessage;
	if(!getNextMessage(inRecipient, lMessage, ioContext)) return false;
	outMessage = lMessage.mBody;
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Takes the oldest message from one island to one recipient, waiting if needed.
 *  \param inFrom Address of the sending island.
 *  \param inRecipient Name of the recipient.
 *  \param outBody Body of the message.
 *  \param ioContext Evolutionary context.
 *  \return True if a message was received, false if the transport knows that
 *    \p inFrom can send no more messages.
 *  \throw Beagle::RunTimeException If the transport times out.
 *
 *  The local queue is searched first (a message may already have been
 *  moved there by getMessages(), when a CommunicationsOp runs in synchronous
 *  mode too); messages there are older than the ones still held by the
 *  transport. Otherwise waitForMessage() is called. Used by
 *  TransportReceiveOp in synchronous mode.
 */
bool Island::Communications::receiveFrom(const std::string& inFrom,
                                         const std::string& inRecipient,
                                         std::string&       outBody,
                                         Beagle::Context&   ioContext)
{
	Beagle_StackTraceBeginM();
	for(MessageQueue::iterator lItr = mMessageQueue.begin();
	    lItr != mMessageQueue.end();
	    ++lItr) {
		if((lItr->mSender == inFrom) && (lItr->mRecipient == inRecipient)) {
			outBody = lItr->mBody;
			mMessageQueue.erase(lItr);
			return true;
		}
	}
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Waiting for a message from island '") + inFrom + "' to '" + inRecipient + "'");
	return waitForMessage(inFrom, inRecipient, outBody, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Records that an island has stopped.
 *  \param inAddress Address of the island.
 *
 *  TermReceiveOp ends the evolution once an island is recorded, and
 *  TransportReceiveOp no longer waits for it. The record is never cleared.
 */
void Island::Communications::setStopped(const std::string& inAddress)
{
	mStopped.insert(inAddress);
}


/*!
 *  \brief Tells whether an island is known to have stopped.
 *  \param inAddress Address of the island.
 *  \return True if setStopped() was called for \p inAddress.
 */
bool Island::Communications::isStopped(const std::string& inAddress) const
{
	return mStopped.find(inAddress) != mStopped.end();
}


/*!
 *  \brief Logs every message of the local queue, at the debug level.
 *  \param ioContext Evolutionary context of the operation.
 *
 *  Logs a warning at the basic level instead if the queue is not valid yet.
 */
void Island::Communications::logAllMessages(Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(!mMessageQueueValid) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			"WARNING: In Communications component: Message queue is not valid.  Consider either inserting the operator 'Island-CommunicationsOp' or calling Communications::getMessages()");
		return;
	}
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Logging all queued messages.  There are ") +
			uint2str((unsigned int)mMessageQueue.size()) +
			" messages");
	for(MessageQueue::const_iterator lItr = mMessageQueue.begin();
	    lItr != mMessageQueue.end();
	    ++lItr) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Message #") + uint2str((unsigned int)(lItr - mMessageQueue.begin())) + ": " +
				"Sender: '" + lItr->mSender +
				"' Recipient: '" + lItr->mRecipient +
				"' Message: '" + lItr->mBody + "'");
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the component: calls readAddress() for each `Address` child.
 *  \param inIter XML node of the component.
 *  \param ioSystem Evolutionary system.
 *
 *  Other children are ignored. A transport that must forget the addresses
 *  it had before clears them, then calls this method.
 */
void Island::Communications::readWithSystem(Beagle::XML::ConstIterator inIter,
                                            Beagle::System&            ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle_LogDebugM(
		ioSystem.getLogger(),
		"Reading configuration for Communications component");
	Component::readWithSystem(inIter, ioSystem);
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Address")) {
			readAddress(lChild, ioSystem);
		}
	}
	Beagle_StackTraceEndM();
}
