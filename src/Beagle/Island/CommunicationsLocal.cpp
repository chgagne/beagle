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
 *  \file   Beagle/Island/CommunicationsLocal.cpp
 *  \brief  Source code of class Island::CommunicationsLocal.
 *  \author Christian Gagne
 */

#include "Beagle/Island.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs the transport of an island and attaches the island to the network.
 *  \param inNetwork Network shared by the islands of the program.
 *  \param inIslandName Name (address) of the island.
 *  \param inName Name of the component.
 *  \throw Beagle::RunTimeException If the network is NULL, or the island name
 *    empty or already attached.
 *
 *  The island name becomes the component's address (getAddress()).
 */
Island::CommunicationsLocal::CommunicationsLocal(LocalNetwork::Handle inNetwork,
                                                 const std::string&   inIslandName,
                                                 const std::string&   inName) :
	Communications(inName),
	mNetwork(inNetwork)
{
	Beagle_StackTraceBeginM();
	if(mNetwork == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsLocal of island '") + inIslandName +
		                               "' needs a LocalNetwork!");
	}
	mNetwork->attach(inIslandName);
	setAddress(inIslandName);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Detaches the island from the network (LocalNetwork::detach()).
 *
 *  Exceptions are swallowed.
 */
Island::CommunicationsLocal::~CommunicationsLocal()
{
	try {
		mNetwork->detach(getAddress());
	} catch(...) { }
}


/*!
 *  \brief Returns the number of islands that evolve at the same time (Beagle::ConcurrentSystemsHint).
 *  \return The number of islands attached to the network now (LocalNetwork::getNumberAttached()).
 */
unsigned int Island::CommunicationsLocal::getConcurrentSystems() const
{
	Beagle_StackTraceBeginM();
	return mNetwork->getNumberAttached();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether an island is or was attached to the network.
 *  \param inAddress Island name.
 *  \return True if \p inAddress was attached at least once (LocalNetwork::isKnown()).
 */
bool Island::CommunicationsLocal::haveAddress(const std::string& inAddress)
{
	Beagle_StackTraceBeginM();
	return mNetwork->isKnown(inAddress);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks the island's migration mode, interval and number of demes
 *    against the other islands' (LocalNetwork::checkMigration()).
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException If they differ (see LocalNetwork::checkMigration()),
 *    or if the timeout is not positive in synchronous migration (Communications::init()).
 *
 *  The interval is `ec.transport.recvinterval` if it is registered, else
 *  `ec.transport.sendinterval`; if neither is, nothing is checked. The
 *  number of demes is the size of `ec.pop.size`, or 0 (not checked) if it is
 *  not registered.
 */
void Island::CommunicationsLocal::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Communications::init(ioSystem);
	const Register& lRegister = ioSystem.getRegister();
	const char*     lKey = NULL;
	if(lRegister.isRegistered("ec.transport.recvinterval"))
		lKey = "ec.transport.recvinterval";
	else if(lRegister.isRegistered("ec.transport.sendinterval"))
		lKey = "ec.transport.sendinterval";
	if(lKey != NULL) {
		const unsigned int lInterval = castHandleT<UInt>(lRegister.getEntry(lKey))->getWrappedValue();
		// The number of demes is the size of ec.pop.size (0, not checked, if it is not registered).
		unsigned int lDemes = 0;
		if(lRegister.isRegistered("ec.pop.size")) {
			UIntArray::Handle lPopSize = castHandleT<UIntArray>(lRegister.getEntry("ec.pop.size"));
			if(lPopSize != NULL) lDemes = (unsigned int)lPopSize->size();
		}
		mNetwork->checkMigration(getAddress(), isSync(), lInterval, lDemes);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends the messages received since the last call (LocalNetwork::drain()).
 *  \param ioQueue Queue the messages are appended to, in arrival order.
 *  \throw Beagle::RunTimeException If the network is aborted.
 */
void Island::CommunicationsLocal::getMessageQueue(MessageQueue& ioQueue)
{
	Beagle_StackTraceBeginM();
	mNetwork->drain(getAddress(), ioQueue);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads one `Address` element and keeps its `name` attribute.
 *  \param inIter The `Address` element, for example `<Address name="island2"/>`.
 *  \param ioSystem Evolutionary system (not used).
 *  \throw Beagle::IOException If the `name` attribute is missing or empty.
 */
void Island::CommunicationsLocal::readAddress(Beagle::XML::ConstIterator inIter, System&)
{
	Beagle_StackTraceBeginM();
	const std::string lName = inIter->getAttribute("name");
	if(lName.empty()) {
		throw Beagle_IOExceptionNodeM(*inIter, "attribute 'name' of tag <Address> expected!");
	}
	mAddresses.push_back(lName);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the component: its `Address` children replace the names kept.
 *  \param inIter XML node of the component.
 *  \param ioSystem Evolutionary system.
 */
void Island::CommunicationsLocal::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mAddresses.clear();
	Communications::readWithSystem(inIter, ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Posts a message to an island's mailbox (LocalNetwork::post(); never blocks).
 *  \param inAddress Name of the receiving island.
 *  \param inRecipient Name of the recipient on the receiving island.
 *  \param inMessage Body of the message.
 *  \param ioContext Evolutionary context (not used).
 *  \throw Beagle::RunTimeException If the network is aborted or \p inAddress
 *    was never attached.
 *
 *  A message to an island that has detached is dropped.
 */
void Island::CommunicationsLocal::sendMessage(const std::string& inAddress,
                                              const std::string& inRecipient,
                                              const std::string& inMessage,
                                              Context&)
{
	Beagle_StackTraceBeginM();
	mNetwork->post(getAddress(), inAddress, inRecipient, inMessage);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Waits for the oldest message from one island to one recipient (LocalNetwork::waitFor()).
 *  \param inFrom Name of the sending island.
 *  \param inRecipient Name of the recipient.
 *  \param outBody Body of the message.
 *  \param ioContext Evolutionary context (not used).
 *  \return True if a message was received, false if \p inFrom has left the
 *    network (detached) and none of its messages to \p inRecipient is left.
 *  \throw Beagle::RunTimeException After `ec.transport.timeout` seconds without a
 *    message, or if the network is aborted.
 *
 *  A negative timeout counts as 0 (the mailbox is searched once); the wait
 *  is capped at \f$10^7\f$ s (about 115 days) so that the deadline does not
 *  overflow the clock.
 */
bool Island::CommunicationsLocal::waitForMessage(const std::string& inFrom,
                                                 const std::string& inRecipient,
                                                 std::string&       outBody,
                                                 Context&)
{
	Beagle_StackTraceBeginM();
	// Negative means no wait; the wait is capped at about 115 days so that the
	// deadline does not overflow the clock.
	const double                    lTimeout = std::min(std::max(getTimeout(), 0.0), 1.0e7);
	const std::chrono::milliseconds lWait((long long)std::ceil(lTimeout * 1000.0));
	return mNetwork->waitFor(getAddress(), inFrom, inRecipient, lWait, outBody);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the names kept, one `Address` element each (`<Address name="island2"/>`).
 *  \param ioStreamer XML streamer.
 *  \param inIndent Whether to indent.
 */
void Island::CommunicationsLocal::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	for(std::vector<std::string>::const_iterator lItr = mAddresses.begin(); lItr != mAddresses.end(); ++lItr) {
		ioStreamer.openTag("Address", inIndent);
		ioStreamer.insertAttribute("name", *lItr);
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}
