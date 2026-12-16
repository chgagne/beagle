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
 *  \file   Beagle/Island/CommunicationsLocal.cpp
 *  \brief  Source code of class Island::CommunicationsLocal.
 */

#include "Beagle/Island.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>

using namespace Beagle;


/*!
 *  \brief Construct the transport of an island and attach the island to the network.
 *  \param inNetwork Network shared by the islands of the program.
 *  \param inIslandName Name (address) of the island.
 *  \param inName Name of the component.
 *  \throw Beagle::RunTimeException If the network is null, or the name empty or already attached.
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
 *  \brief Detach the island from the network.
 */
Island::CommunicationsLocal::~CommunicationsLocal()
{
	try {
		mNetwork->detach(getAddress());
	} catch(...) { }
}


/*!
 *  \brief Return true if an island of that name is (or was) attached to the network.
 *  \param inAddress Island name.
 */
bool Island::CommunicationsLocal::haveAddress(const std::string& inAddress)
{
	Beagle_StackTraceBeginM();
	return mNetwork->isKnown(inAddress);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Check the island's migration mode, interval and number of demes
 *    against the other islands' (LocalNetwork::checkMigration()).
 *  \param ioSystem Evolutionary system.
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
 *  \brief Append the messages received since the last call.
 *  \param ioQueue Queue the messages are appended to, in arrival order.
 */
void Island::CommunicationsLocal::getMessageQueue(MessageQueue& ioQueue)
{
	Beagle_StackTraceBeginM();
	mNetwork->drain(getAddress(), ioQueue);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Read an island address: \c <Address name="island2"/>.
 *  \param inIter The \c <Address> element.
 *  \throw Beagle::IOException If the name attribute is missing.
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
 *  \brief Read the component (its \c <Address> children, if any).
 *  \param inIter XML iterator on the element.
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
 *  \brief Post a message to an island (never blocks).
 *  \param inAddress Name of the receiving island.
 *  \param inRecipient Name of the recipient on the receiving island.
 *  \param inMessage Body of the message.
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
 *  \brief Wait for the oldest message from island \c inFrom to \c inRecipient.
 *  \param inFrom Name of the sending island.
 *  \param inRecipient Name of the recipient.
 *  \param outBody Body of the message.
 *  \return True if a message was received, false if \c inFrom has left the network.
 *  \throw Beagle::RunTimeException After ec.transport.timeout seconds without a
 *    message, or if the network is aborted.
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
 *  \brief Write the addresses read (\c <Address name="..."/>).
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
