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
 *  \file   Beagle/Island/LocalNetwork.cpp
 *  \brief  Source code of class Island::LocalNetwork.
 *  \author Christian Gagne
 */

#include "Beagle/Island.hpp"

#include <sstream>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs an empty network (no island, not aborted).
 */
Island::LocalNetwork::LocalNetwork() :
	mAborted(false)
{ }


/*!
 *  \brief Aborts the network.
 *
 *  Threads waiting in waitFor() are released with a Beagle::RunTimeException,
 *  and so are later calls to post(), drain() and waitFor(). attach(),
 *  detach() and checkMigration() still work.
 */
void Island::LocalNetwork::abort()
{
	Beagle_StackTraceBeginM();
	std::lock_guard<std::mutex> lLock(mMutex);
	mAborted = true;
	notifyAll();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Attaches an island: creates its mailbox, or reopens it after a detach().
 *  \param inIsland Name of the island.
 *  \throw Beagle::RunTimeException If the name is empty or an island of that name is attached.
 */
void Island::LocalNetwork::attach(const std::string& inIsland)
{
	Beagle_StackTraceBeginM();
	if(inIsland.empty()) {
		throw Beagle_RunTimeExceptionM("an island of an in-process network needs a name!");
	}
	std::lock_guard<std::mutex> lLock(mMutex);
	MailboxMap::iterator        lItr = mMailboxes.find(inIsland);
	if(lItr == mMailboxes.end()) {
		mMailboxes[inIsland].reset(new Mailbox);
	} else if(lItr->second->mAttached) {
		throw Beagle_RunTimeExceptionM(std::string("an island named '") + inIsland +
		                               "' is already attached to this in-process network: "
		                               "each island needs its own name!");
	} else {
		lItr->second->mAttached = true;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Records the migration mode of an island and checks it against the other islands'.
 *  \param inIsland Name of the island.
 *  \param inSync Whether the island migrates synchronously (`ec.transport.sync`).
 *  \param inInterval Migration interval of the island, in generations.
 *  \param inDemes Number of demes of the island (0 if unknown: not checked).
 *  \throw Beagle::RunTimeException If an island already recorded uses the other
 *    mode, or if both are synchronous with different intervals or numbers of demes.
 *
 *  In synchronous migration an island waits for one message per neighbour at
 *  each receive step and deme, so every island must send and receive at the
 *  same generations, with as many demes; asynchronous islands can differ.
 *  A second call for the same island replaces its record and is not
 *  compared with it.
 */
void Island::LocalNetwork::checkMigration(const std::string& inIsland, bool inSync, unsigned int inInterval,
                                          unsigned int inDemes)
{
	Beagle_StackTraceBeginM();
	std::lock_guard<std::mutex> lLock(mMutex);
	for(std::map<std::string, Migration>::const_iterator lItr = mMigrations.begin();
	    lItr != mMigrations.end(); ++lItr) {
		if(lItr->first == inIsland) continue;
		if(lItr->second.mSync != inSync) {
			throw Beagle_RunTimeExceptionM(std::string("island '") + inIsland + "' uses " +
			                               (inSync ? "synchronous" : "asynchronous") + " migration but island '" +
			                               lItr->first + "' uses " + (inSync ? "asynchronous" : "synchronous") +
			                               " migration: set the same ec.transport.sync on every island!");
		}
		if(inSync && (lItr->second.mInterval != inInterval)) {
			std::ostringstream lOSS;
			lOSS << "synchronous migration (ec.transport.sync) requires the same migration interval on ";
			lOSS << "every island, but island '" << inIsland << "' migrates every " << inInterval;
			lOSS << " generations and island '" << lItr->first << "' every " << lItr->second.mInterval;
			lOSS << " (ec.transport.sendinterval and ec.transport.recvinterval)!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		if(inSync && (inDemes != 0) && (lItr->second.mDemes != 0) && (lItr->second.mDemes != inDemes)) {
			std::ostringstream lOSS;
			lOSS << "synchronous migration (ec.transport.sync) requires the same number of demes on ";
			lOSS << "every island (deme i of an island migrates to deme i of the next), but island '";
			lOSS << inIsland << "' has " << inDemes << " deme(s) and island '" << lItr->first << "' has ";
			lOSS << lItr->second.mDemes << " (ec.pop.size)!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
	}
	Migration lMigration;
	lMigration.mSync = inSync;
	lMigration.mInterval = inInterval;
	lMigration.mDemes = inDemes;
	mMigrations[inIsland] = lMigration;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Detaches an island (nothing if it is not attached).
 *  \param inIsland Name of the island.
 *
 *  Its mailbox is emptied, its migration record forgotten, and messages
 *  posted to it afterwards are dropped. Islands waiting for a message from
 *  it are woken: they get the messages it sent before, then waitFor()
 *  returns false. A thread of the island itself waiting in waitFor() throws.
 */
void Island::LocalNetwork::detach(const std::string& inIsland)
{
	Beagle_StackTraceBeginM();
	std::lock_guard<std::mutex> lLock(mMutex);
	MailboxMap::iterator        lItr = mMailboxes.find(inIsland);
	if((lItr == mMailboxes.end()) || !lItr->second->mAttached) return;
	lItr->second->mAttached = false;
	lItr->second->mQueue.clear();
	mMigrations.erase(inIsland);
	notifyAll();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Takes every message of an island's mailbox, without waiting.
 *  \param inIsland Name of the island.
 *  \param ioQueue Queue the messages are appended to, in arrival order.
 *  \throw Beagle::RunTimeException If the island is not attached or the network is aborted.
 */
void Island::LocalNetwork::drain(const std::string& inIsland, Communications::MessageQueue& ioQueue)
{
	Beagle_StackTraceBeginM();
	std::lock_guard<std::mutex> lLock(mMutex);
	Mailbox&                    lMailbox = getAttachedMailbox(inIsland, "take its messages");
	ioQueue.insert(ioQueue.end(), lMailbox.mQueue.begin(), lMailbox.mQueue.end());
	lMailbox.mQueue.clear();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the mailbox of an attached island (call with the lock held).
 *  \param inIsland Name of the island.
 *  \param inAction What the island tries to do (for the error message).
 *  \return The mailbox; the reference stays valid while the network exists.
 *  \throw Beagle::RunTimeException If the network is aborted or the island not attached.
 */
Island::LocalNetwork::Mailbox& Island::LocalNetwork::getAttachedMailbox(const std::string& inIsland,
                                                                        const char*        inAction)
{
	Beagle_StackTraceBeginM();
	if(mAborted) {
		throw Beagle_RunTimeExceptionM(std::string("the in-process island network was aborted: island '") +
		                               inIsland + "' cannot " + inAction + "!");
	}
	MailboxMap::iterator lItr = mMailboxes.find(inIsland);
	if((lItr == mMailboxes.end()) || !lItr->second->mAttached) {
		throw Beagle_RunTimeExceptionM(std::string("island '") + inIsland +
		                               "' is not attached to the in-process network: it cannot " + inAction + "!");
	}
	return *lItr->second;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether the network was aborted.
 *  \return True after abort().
 */
bool Island::LocalNetwork::isAborted() const
{
	std::lock_guard<std::mutex> lLock(mMutex);
	return mAborted;
}


/*!
 *  \brief Returns the number of islands attached now.
 *  \return Number of islands attached and not detached since.
 *
 *  Beagle::Island::CommunicationsLocal::getConcurrentSystems() returns it. It
 *  is final once the program has constructed the CommunicationsLocal of every
 *  island, which must happen before any island thread starts (see the class
 *  description).
 */
unsigned int Island::LocalNetwork::getNumberAttached() const
{
	std::lock_guard<std::mutex> lLock(mMutex);
	unsigned int                lCount = 0;
	for(MailboxMap::const_iterator lItr = mMailboxes.begin(); lItr != mMailboxes.end(); ++lItr) {
		if(lItr->second->mAttached) ++lCount;
	}
	return lCount;
}


/*!
 *  \brief Tells whether an island is attached now.
 *  \param inIsland Name of the island.
 *  \return True if \p inIsland was attached and not detached since.
 */
bool Island::LocalNetwork::isAttached(const std::string& inIsland) const
{
	std::lock_guard<std::mutex> lLock(mMutex);
	MailboxMap::const_iterator  lItr = mMailboxes.find(inIsland);
	return (lItr != mMailboxes.end()) && lItr->second->mAttached;
}


/*!
 *  \brief Tells whether an island is attached now or was before.
 *  \param inIsland Name of the island.
 *  \return True if \p inIsland has a mailbox (attached at least once).
 */
bool Island::LocalNetwork::isKnown(const std::string& inIsland) const
{
	std::lock_guard<std::mutex> lLock(mMutex);
	return mMailboxes.find(inIsland) != mMailboxes.end();
}


/*!
 *  \brief Wakes every thread waiting in waitFor() (call with the lock held).
 */
void Island::LocalNetwork::notifyAll()
{
	for(MailboxMap::iterator lItr = mMailboxes.begin(); lItr != mMailboxes.end(); ++lItr) {
		lItr->second->mCondition.notify_all();
	}
}


/*!
 *  \brief Posts a message to an island's mailbox (never blocks).
 *  \param inFrom Name of the sending island.
 *  \param inTo Name of the receiving island.
 *  \param inRecipient Name of the recipient (an operator) on the receiving island.
 *  \param inBody Body of the message.
 *  \throw Beagle::RunTimeException If the network is aborted or no island named
 *    \p inTo was ever attached.
 *
 *  A message to an island that has detached is dropped. The sender need not
 *  be attached. The waiting thread of the receiving island, if any, is woken.
 */
void Island::LocalNetwork::post(const std::string& inFrom,
                                const std::string& inTo,
                                const std::string& inRecipient,
                                std::string        inBody)
{
	Beagle_StackTraceBeginM();
	std::lock_guard<std::mutex> lLock(mMutex);
	if(mAborted) {
		throw Beagle_RunTimeExceptionM(std::string("the in-process island network was aborted: island '") +
		                               inFrom + "' cannot send to island '" + inTo + "'!");
	}
	MailboxMap::iterator lItr = mMailboxes.find(inTo);
	if(lItr == mMailboxes.end()) {
		throw Beagle_RunTimeExceptionM(std::string("island '") + inFrom + "' sends to island '" + inTo +
		                               "', which is not attached to the in-process network!");
	}
	Mailbox& lMailbox = *lItr->second;
	if(!lMailbox.mAttached) return;
	Communications::Message lMessage;
	lMessage.mSender = inFrom;
	lMessage.mRecipient = inRecipient;
	lMessage.mBody = std::move(inBody);
	lMailbox.mQueue.push_back(std::move(lMessage));
	lMailbox.mCondition.notify_all();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Takes the oldest message from one island to one recipient, waiting for it if needed.
 *  \param inIsland Name of the receiving island (the caller).
 *  \param inFrom Name of the sending island.
 *  \param inRecipient Name of the recipient.
 *  \param inTimeout Longest wait, counted from the call.
 *  \param outBody Body of the message, if one was taken.
 *  \return True if a message was taken; false if \p inFrom has detached and
 *    no message from it to \p inRecipient is left.
 *  \throw Beagle::RunTimeException If no message comes within the timeout, if
 *    the network is aborted (also during the wait), if \p inIsland is not
 *    attached (also if it is detached during the wait), or if no island named
 *    \p inFrom was ever attached.
 *
 *  Messages from other islands, or to other recipients, stay in the mailbox
 *  in their arrival order. After the deadline, the mailbox is searched once
 *  more before the timeout is reported, so a message that arrived just in
 *  time is still taken.
 */
bool Island::LocalNetwork::waitFor(const std::string&        inIsland,
                                   const std::string&        inFrom,
                                   const std::string&        inRecipient,
                                   std::chrono::milliseconds inTimeout,
                                   std::string&              outBody)
{
	Beagle_StackTraceBeginM();
	const std::chrono::steady_clock::time_point lDeadline = std::chrono::steady_clock::now() + inTimeout;
	std::unique_lock<std::mutex>                lLock(mMutex);
	Mailbox&                                    lMailbox = getAttachedMailbox(inIsland, "receive");
	MailboxMap::const_iterator                  lFromItr = mMailboxes.find(inFrom);
	if(lFromItr == mMailboxes.end()) {
		throw Beagle_RunTimeExceptionM(std::string("island '") + inIsland + "' waits for a message from island '" +
		                               inFrom + "', which is not attached to the in-process network!");
	}
	const Mailbox& lFromMailbox = *lFromItr->second;
	bool           lTimedOut = false;
	for(;;) {
		if(mAborted) {
			throw Beagle_RunTimeExceptionM(std::string("the in-process island network was aborted while island '") +
			                               inIsland + "' was waiting for a message from island '" + inFrom + "'!");
		}
		// The mailbox may have been detached by another thread during the wait.
		if(!lMailbox.mAttached) {
			throw Beagle_RunTimeExceptionM(std::string("island '") + inIsland +
			                               "' was detached from the in-process network while waiting for a "
			                               "message from island '" +
			                               inFrom + "'!");
		}
		for(Communications::MessageQueue::iterator lItr = lMailbox.mQueue.begin();
		    lItr != lMailbox.mQueue.end(); ++lItr) {
			if((lItr->mSender == inFrom) && (lItr->mRecipient == inRecipient)) {
				outBody = std::move(lItr->mBody);
				lMailbox.mQueue.erase(lItr);
				return true;
			}
		}
		if(!lFromMailbox.mAttached) return false;
		if(lTimedOut) {
			std::ostringstream lOSS;
			lOSS << "island '" << inIsland << "' waited " << (double(inTimeout.count()) / 1000.0);
			lOSS << " s for a message from island '" << inFrom << "' to '" << inRecipient;
			lOSS << "' and none came (ec.transport.timeout): check that island '" << inFrom;
			lOSS << "' sends to island '" << inIsland << "' at every migration step, with the same ";
			lOSS << "ec.transport.sendinterval and ec.transport.recvinterval on both islands";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		if(lMailbox.mCondition.wait_until(lLock, lDeadline) == std::cv_status::timeout) {
			lTimedOut = true;   // check once more, then throw
		}
	}
	Beagle_StackTraceEndM();
}
