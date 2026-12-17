/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle/Island/SendOp.cpp
 *  \brief  Source code of class Island::SendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

#include <string>

using namespace Beagle;


/*!
 *  \brief Construct SendOp.
 *  \param inCommsName Name of the Communications component.
 *  \param inDefaultRecipient Recipient of the SendTo entries that name none.
 *  \param inName Name of this operator.
 */
Island::SendOp::SendOp(const std::string& inCommsName,
                       const std::string& inDefaultRecipient,
                       const std::string& inName) :
	Operator(inName),
	mCommsName(inCommsName),
	mDefaultRecipient(inDefaultRecipient)
{ }


/*!
 *  \brief SendOp destructor.
 */
Island::SendOp::~SendOp()
{ }


/*!
 *  \brief Add address to list of addresses to send to.
 *  \param inAddress Name of address to send to.
 *  \param inRecipient Name of recipient at the receiving end (empty: the default recipient).
 */
void Island::SendOp::addAddress(const std::string& inAddress, const std::string& inRecipient)
{
	mAddresses.push_back(std::make_pair(inAddress, inRecipient));
}


/*!
 *  \brief Return the recipient used for the SendTo entries that name none.
 */
std::string Island::SendOp::getDefaultRecipient() const
{
	return mDefaultRecipient;
}


/*!
 *  \brief Initialize SendOp: check that the Communications component exists
 *    and knows every SendTo island.
 *  \param ioSystem Evolutionary System.
 *  \throw Beagle::RunTimeException If it does not.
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
 *  \brief Logs a warning if address list is empty or if an address is unknown.
 *  \param ioContext Context of the evolution.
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
 *  \brief Read the operator: attribute \c comms and the \c <SendTo> children.
 *  \param inIter XML source.
 *  \param ioSystem Evolutionary system.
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
 *  \brief Send a message via the Communications component to every SendTo address.
 *  \param inMessage Message to send.
 *  \param ioContext Evolutionary context.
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
 *  \brief Write a send operator into an XML stream.
 *  \param ioStreamer XML stream in which the operator is written.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Writes the \c comms attribute (read back by readWithSystem()) and the
 *  \c <SendTo> children.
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
 *  \brief Write the \c <SendTo> children.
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
