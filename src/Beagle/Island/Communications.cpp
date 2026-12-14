/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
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
 *  \brief Construct Communications component with name inName
 *  \param inName Name of the Communications component.
 */
Island::Communications::Communications(const std::string& inName) :
		Component(inName),
		mMessageQueueValid(false)
{ }


/*!
 *  \brief Return the Communications component named \c inName of a System.
 *  \param ioSystem Evolutionary system.
 *  \param inName Name of the component.
 *  \param inUser Name of the operator that needs it (for the error message).
 *  \throw Beagle::RunTimeException If the System has no such Communications component.
 */
Island::Communications::Handle Island::Communications::find(System& ioSystem,
        const std::string& inName,
        const std::string& inUser)
{
	Beagle_StackTraceBeginM();
	Component::Handle lComponent = ioSystem.haveComponent(inName);
	if((lComponent == NULL) || (dynamic_cast<Communications*>(lComponent.getPointer()) == NULL)) {
		throw Beagle_RunTimeExceptionM(std::string("island-model operator '")+inUser+
		                               "' found no Communications component named '"+inName+
		                               "' in its System: add a transport (an Island::Communications) "
		                               "to the System (System::addComponent) before initializing the evolver!");
	}
	return castHandleT<Communications>(lComponent);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Register parameter ec.transport.sync (if not already registered).
 *  \param ioSystem Evolutionary system.
 *  \return Handle to the parameter.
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
	    lOSS.str()
	);
	return castHandleT<Bool>(
	           ioSystem.getRegister().insertEntry("ec.transport.sync", new Bool(true), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Register parameter ec.transport.timeout (if not already registered).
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
	    "Longest wait, in seconds, for a message from another island in synchronous migration; "
	    "the run stops with an error when it is exceeded."
	);
	return castHandleT<Double>(
	           ioSystem.getRegister().insertEntry("ec.transport.timeout", new Double(60.0), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Register the parameters of the component.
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
 *  \brief Return true if migration is synchronous (ec.transport.sync).
 *
 *  Returns the default (true) if the parameter is not registered yet.
 */
bool Island::Communications::isSync() const
{
	return (mSync == NULL) ? true : mSync->getWrappedValue();
}


/*!
 *  \brief Return the longest wait of waitForMessage(), in seconds (ec.transport.timeout).
 *
 *  Returns the default (60) if the parameter is not registered yet.
 */
double Island::Communications::getTimeout() const
{
	return (mTimeout == NULL) ? 60.0 : mTimeout->getWrappedValue();
}


/*!
 *  \brief Add inRecipient to list of do-not-purge recipients.
 *  Recipients on this list will not have their messages purged during
 *  a call to getMessages().
 *  \param inRecipient Name of recipient to add to list.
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
 *  \brief Delete the queued messages whose recipient is not on the do-not-purge list.
 *  \param ioContext Evolutionary context.
 *  \param inPurgeEverything If true, first take every message the transport
 *    has received (getMessageQueue()), then delete every message, including
 *    those of the do-not-purge list.
 */
void Island::Communications::purgeMessages(Beagle::Context& ioContext,
        bool inPurgeEverything)
{
	Beagle_StackTraceBeginM();
	if (inPurgeEverything) {
		Beagle_LogVerboseM(
		    ioContext.getSystem().getLogger(),
		    "Getting messages for complete purge"
		);
		getMessageQueue(mMessageQueue);
		mMessageQueueValid = true;
	}

	// Loop through messages deleting those that aren't in the do-not-purge list
	const unsigned int lSizeBefore = (unsigned int)mMessageQueue.size();
	MessageQueue::iterator lMsgItr = mMessageQueue.begin();
	while (lMsgItr != mMessageQueue.end()) {
		bool lPurge = true;
		if (!inPurgeEverything) {
			for(DoNotPurgeListType::const_iterator lPurgeItr = mDoNotPurgeList.begin();
			        lPurgeItr != mDoNotPurgeList.end();
			        ++lPurgeItr) {
				if ( *lPurgeItr == lMsgItr->mRecipient ) {
					lPurge = false;
					break;
				}
			}
		}
		if (lPurge) {
			Beagle_LogDetailedM(
			    ioContext.getSystem().getLogger(),
			    std::string("Purging uncleared message: ")+
			    "Sender: '"+lMsgItr->mSender+
			    "' Recipient: '"+lMsgItr->mRecipient+
			    "' Message: '"+lMsgItr->mBody+"'"
			);
			lMsgItr = mMessageQueue.erase( lMsgItr );
		} else {
			++lMsgItr;
		}
	}
	Beagle_LogDetailedM(
	    ioContext.getSystem().getLogger(),
	    uint2str(lSizeBefore-(unsigned int)mMessageQueue.size())+(" messages were purged; ")+
	    uint2str((unsigned int)mMessageQueue.size())+" messages remain"
	);
	Beagle_StackTraceEndM();
}



/*!
 *  \brief Purge the queue (see purgeMessages()) and append the newly received messages.
 *  \param ioContext Evolutionary context of the operation.
 *
 *  The messages of the do-not-purge recipients stay in the queue, before the new ones.
 */
void Island::Communications::getMessages(Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if (!mMessageQueue.empty()) {
		Beagle_LogDetailedM(
		    ioContext.getSystem().getLogger(),
		    std::string("There are ")+uint2str((unsigned int)mMessageQueue.size())+
		    " messages that have not been taken; those of recipients not on the do-not-purge list are deleted"
		);
		purgeMessages(ioContext);
	}
	Beagle_LogDebugM(
	    ioContext.getSystem().getLogger(),
	    "Getting messages"
	);
	getMessageQueue(mMessageQueue);
	Beagle_LogDebugM(
	    ioContext.getSystem().getLogger(),
	    std::string("There are now ")+uint2str((unsigned int)mMessageQueue.size())+" messages in the queue"
	);
	mMessageQueueValid = true;
	Beagle_StackTraceEndM();
}



/*!
 *  \brief Take the oldest queued message for a recipient.
 *  \param inRecipient Recipient whose message is wanted.
 *  \param outMessage The message found, if this method returned true.
 *  \param ioContext Evolutionary context of the operation.
 *  \return True if a message was found, false otherwise.
 *
 *  Only the local queue is searched; it is filled by getMessages().
 */
bool Island::Communications::getNextMessage(const std::string& inRecipient,
        Message& outMessage,
        Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if (!mMessageQueueValid) {
		Beagle_LogBasicM(
		    ioContext.getSystem().getLogger(),
		    "WARNING: In Communications component: Message queue is not valid.  Consider either inserting the operator 'Island-CommunicationsOp' or calling Communications::getMessages()"
		);
		return false;
	}
	Beagle_LogDebugM(
	    ioContext.getSystem().getLogger(),
	    std::string("Searching for message for recipient '")+inRecipient+"' among "+
	    uint2str((unsigned int)mMessageQueue.size())+" queued messages"
	);
	for (MessageQueue::iterator lItr = mMessageQueue.begin();
	        lItr != mMessageQueue.end();
	        ++lItr) {
		if (lItr->mRecipient == inRecipient) {
			outMessage = *lItr;
			mMessageQueue.erase(lItr);
			return true;
		}
	}
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Take the body of the oldest queued message for a recipient.
 *  \param inRecipient Recipient whose message is wanted.
 *  \param outMessage Body of the message found, if this method returned true.
 *  \param ioContext Evolutionary context of the operation.
 *  \return True if a message was found, false otherwise.
 */
bool Island::Communications::getNextMessage(const std::string& inRecipient,
        std::string& outMessage,
        Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Message lMessage;
	if(!getNextMessage(inRecipient, lMessage, ioContext)) return false;
	outMessage = lMessage.mBody;
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Take the oldest message from island \c inFrom to \c inRecipient, waiting if needed.
 *  \param inFrom Address of the sending island.
 *  \param inRecipient Name of the recipient.
 *  \param outBody Body of the message.
 *  \param ioContext Evolutionary context.
 *  \return True if a message was received, false if the transport knows that
 *    \c inFrom can send no more messages.
 *  \throw Beagle::RunTimeException If the transport times out.
 *
 *  The local queue is searched first (a message may already have been
 *  moved there by getMessages()); messages there are older than the ones
 *  still held by the transport. Otherwise waitForMessage() is called.
 */
bool Island::Communications::receiveFrom(const std::string& inFrom,
        const std::string& inRecipient,
        std::string& outBody,
        Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	for (MessageQueue::iterator lItr = mMessageQueue.begin();
	        lItr != mMessageQueue.end();
	        ++lItr) {
		if ((lItr->mSender == inFrom) && (lItr->mRecipient == inRecipient)) {
			outBody = lItr->mBody;
			mMessageQueue.erase(lItr);
			return true;
		}
	}
	Beagle_LogDebugM(
	    ioContext.getSystem().getLogger(),
	    std::string("Waiting for a message from island '")+inFrom+"' to '"+inRecipient+"'"
	);
	return waitForMessage(inFrom, inRecipient, outBody, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Record that the island at \c inAddress has stopped.
 *  \param inAddress Address of the island.
 */
void Island::Communications::setStopped(const std::string& inAddress)
{
	mStopped.insert(inAddress);
}


/*!
 *  \brief Return true if the island at \c inAddress is known to have stopped.
 *  \param inAddress Address of the island.
 */
bool Island::Communications::isStopped(const std::string& inAddress) const
{
	return mStopped.find(inAddress) != mStopped.end();
}


/*!
 *  \brief Log all messages in the queue (at the debug level).
 *  \param ioContext Evolutionary context of the operation.
 */
void Island::Communications::logAllMessages(Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if (!mMessageQueueValid) {
		Beagle_LogBasicM(
		    ioContext.getSystem().getLogger(),
		    "WARNING: In Communications component: Message queue is not valid.  Consider either inserting the operator 'Island-CommunicationsOp' or calling Communications::getMessages()"
		);
		return;
	}
	Beagle_LogDebugM(
	    ioContext.getSystem().getLogger(),
	    std::string("Logging all queued messages.  There are ")+
	    uint2str((unsigned int)mMessageQueue.size())+
	    " messages"
	);
	for (MessageQueue::const_iterator lItr = mMessageQueue.begin();
	        lItr != mMessageQueue.end();
	        ++lItr) {
		Beagle_LogDebugM(
		    ioContext.getSystem().getLogger(),
		    std::string("Message #")+uint2str((unsigned int)(lItr-mMessageQueue.begin()))+": "+
		    "Sender: '"+lItr->mSender+
		    "' Recipient: '"+lItr->mRecipient+
		    "' Message: '"+lItr->mBody+"'"
		);
	}
	Beagle_StackTraceEndM();
}



/*!
 *  \brief Read the Communications component from an XML source.
 *  Calls readAddress() for each \c <Address> child.
 *  \param inIter Iterator to XML node to read component from.
 *  \param ioSystem Evolutionary system.
 */
void Island::Communications::readWithSystem(Beagle::XML::ConstIterator inIter,
        Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle_LogDebugM(
	    ioSystem.getLogger(),
	    "Reading configuration for Communications component"
	);
	Component::readWithSystem(inIter, ioSystem);
	for(Beagle::XML::ConstIterator lChild=inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType()==Beagle::XML::eData) && (lChild->getValue()=="Address")) {
			readAddress(lChild, ioSystem);
		}
	}
	Beagle_StackTraceEndM();
}
