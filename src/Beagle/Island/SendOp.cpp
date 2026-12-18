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
 *  \file   Beagle/Island/SendOp.cpp
 *  \brief  Source code of class Island::SendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs the operator, with no destination.
 *  \param inCommsName Name of the Communications component; can be set by the attribute `comms`.
 *  \param inDefaultRecipient Recipient of the destinations that name none.
 *  \param inName Name of the operator, used as its XML tag.
 */
Island::SendOp::SendOp(const std::string& inCommsName,
                       const std::string& inDefaultRecipient,
                       const std::string& inName) :
	Operator(inName),
	mCommsName(inCommsName),
	mDefaultRecipient(inDefaultRecipient)
{ }


/*!
 *  \brief Destructs the operator.
 */
Island::SendOp::~SendOp()
{ }


/*!
 *  \brief Adds a destination at the end of the list.
 *  \param inAddress Address (island name) to send to.
 *  \param inRecipient Name of the recipient on the receiving island (empty: the default recipient).
 *
 *  The address is checked by init(), not here.
 */
void Island::SendOp::addAddress(const std::string& inAddress, const std::string& inRecipient)
{
	mAddresses.push_back(std::make_pair(inAddress, inRecipient));
}


/*!
 *  \brief Returns the recipient of the destinations that name none.
 *  \return The default recipient given to the constructor.
 */
std::string Island::SendOp::getDefaultRecipient() const
{
	return mDefaultRecipient;
}


/*!
 *  \brief Initializes the operator: checks that the Communications component
 *    exists and knows every destination.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException If the component is missing, or if
 *    Communications::haveAddress() is false for a destination.
 */
void Island::SendOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Operator::init(ioSystem);
	Communications::Handle lComms = Communications::find(ioSystem, mCommsName, getName());
	for(AddressesType::const_iterator lItr = mAddresses.begin(); lItr != mAddresses.end(); ++lItr) {
		if(!lComms->haveAddress(lItr->first)) {
			throw Beagle_RunTimeExceptionM(std::string("'") + getName() + "' of island '" + lComms->getAddress() +
			                               "' sends to island '" + lItr->first + "', which its "
			                                                                     "Communications component '" +
			                               mCommsName + "' does not know!");
		}
	}
	Beagle_LogDebugM(
		ioSystem.getLogger(),
		getName() + " has " + uint2str((unsigned int)mAddresses.size()) +
			" address/recipient pairs; its Communications component is '" + mCommsName + "'");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Logs a warning if the destination list is empty or if a destination is unknown.
 *  \param ioDeme Current deme (not used).
 *  \param ioContext Evolutionary context.
 *  \throw Beagle::RunTimeException If the System has no such Communications component.
 *
 *  Sends nothing; the subclasses call it first in their operate().
 */
void Island::SendOp::operate(Deme&, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mAddresses.empty()) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			std::string("WARNING: In SendOp::operate(): There are no addresses specified for operator '") +
				getName() + "'");
	}

	Communications::Handle lComms = Communications::find(ioContext.getSystem(), mCommsName, getName());
	for(AddressesType::const_iterator lItr = mAddresses.begin();
	    lItr != mAddresses.end();
	    ++lItr) {
		if(!(lComms->haveAddress(lItr->first))) {
			Beagle_LogBasicM(
				ioContext.getSystem().getLogger(),
				std::string("WARNING: In SendOp::operate(): Address '") + lItr->first + "' for operator '" +
					getName() + "' is not known by communications component named '" + mCommsName + "'");
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator: the attribute `comms` and the `SendTo` children.
 *  \param inIter XML node of the operator.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::IOException If a `SendTo` child has no `address` attribute.
 *
 *  The destinations read replace those held before.
 */
void Island::SendOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Operator::readWithSystem(inIter, ioSystem);
	mAddresses.clear();

	if(inIter->isDefined("comms")) {
		mCommsName = inIter->getAttribute("comms");
	}

	for(Beagle::XML::ConstIterator lItr = inIter->getFirstChild(); lItr; ++lItr) {
		if((lItr->getType() == Beagle::XML::eData) && (lItr->getValue() == "SendTo")) {
			if(!lItr->isDefined("address")) {
				throw Beagle_IOExceptionNodeM(*lItr,
				                              std::string("attribute 'address' of tag <SendTo> expected for operator '") +
				                                  getName() + "'");
			}
			addAddress(lItr->getAttribute("address"), lItr->getAttribute("recipient"));
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sends one message to each destination, in order.
 *  \param inMessage Body of the message.
 *  \param ioContext Evolutionary context.
 *  \throw Beagle::RunTimeException If the System has no such Communications
 *    component; exceptions of Communications::sendMessage() pass through.
 *
 *  The recipient is the destination's, or getDefaultRecipient() if it names
 *  none. With no destination, logs a warning and sends nothing.
 */
void Island::SendOp::sendToAll(const std::string& inMessage, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mAddresses.empty()) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			std::string("WARNING: In SendOp::sendToAll(): There are no addresses specified for operator '") +
				getName() + "'");
		return;
	}

	Communications::Handle lComms = Communications::find(ioContext.getSystem(), mCommsName, getName());
	for(AddressesType::const_iterator lItr = mAddresses.begin();
	    lItr != mAddresses.end();
	    ++lItr) {
		const std::string lRecipient = lItr->second.empty() ? getDefaultRecipient() : lItr->second;
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Sending to '") + lItr->first + "', recipient '" + lRecipient + "'");
		lComms->sendMessage(lItr->first, lRecipient, inMessage, ioContext);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator into an XML stream.
 *  \param ioStreamer XML stream in which the operator is written.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Writes the attribute `comms` and the `SendTo` children (writeAddresses()),
 *  as read by readWithSystem().
 */
void Island::SendOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("comms", mCommsName);
	writeAddresses(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes one `SendTo` element per destination.
 *  \param ioStreamer XML stream in which the operator is written.
 *  \param inIndent Whether XML output should be indented.
 *
 *  The recipient is written only if one was given.
 */
void Island::SendOp::writeAddresses(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	for(AddressesType::const_iterator lItr = mAddresses.begin();
	    lItr != mAddresses.end();
	    ++lItr) {
		ioStreamer.openTag("SendTo", inIndent);
		ioStreamer.insertAttribute("address", lItr->first);
		if(!lItr->second.empty()) ioStreamer.insertAttribute("recipient", lItr->second);
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}
