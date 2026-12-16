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
 *  \file   Beagle/Island/TermSendOp.cpp
 *  \brief  Source code of class Island::TermSendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

#include <set>
#include <sstream>
#include <string>

using namespace Beagle;


/*!
 *  \brief Construct a TermSendOp.
 *  \param inCommsName Name of the Communications component.
 *  \param inName Name of the operator.
 *
 *  SendTo entries without a recipient get getDefaultRecipient(), which depends
 *  on ec.transport.sync.
 */
Island::TermSendOp::TermSendOp(const std::string& inCommsName,
                               const std::string& inName) :
	SendOp(inCommsName, std::string(), inName),
	mSendToChecked(false)
{ }


/*!
 *  \brief Return the default recipient: "Island-TransportReceiveOp" in
 *    synchronous mode, "Island-TermReceiveOp" otherwise.
 */
std::string Island::TermSendOp::getDefaultRecipient() const
{
	if((mSync != NULL) && mSync->getWrappedValue()) return "Island-TransportReceiveOp";
	return "Island-TermReceiveOp";
}


/*!
 *  \brief Register the parameters of the operator.
 *  \param ioSystem Reference to the evolutionary system.
 */
void Island::TermSendOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SendOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Flag for sending termination-on-success",
			"Bool",
			"1",
			"Flag to indicate if termination messages should be sent when the evolution succeeds "
			"(asynchronous migration only; always sent in synchronous migration).");
		mSendOnSuccess = castHandleT<Bool>(
			ioSystem.getRegister().insertEntry("ec.term.sendonsuccess", new Bool(true), lDescription));
	}
	{
		Register::Description lDescription(
			"Flag for sending termination-on-failure",
			"Bool",
			"0",
			"Flag to indicate if termination messages should be sent when the evolution fails "
			"(asynchronous migration only; always sent in synchronous migration).");
		mSendOnFailure = castHandleT<Bool>(
			ioSystem.getRegister().insertEntry("ec.term.sendonfailure", new Bool(false), lDescription));
	}
	mSync = Communications::registerSyncParam(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initialize the operator.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException In synchronous mode, if a TransportSendOp
 *    initialized before sends to an island that this operator does not send to.
 */
void Island::TermSendOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SendOp::init(ioSystem);
	mSendToChecked = false;
	if(!mSync->getWrappedValue()) return;
	checkTransportSendTo(*Communications::find(ioSystem, mCommsName, getName()));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief In synchronous mode, check that this operator sends to every island
 *    that a TransportSendOp initialized so far sends to.
 *  \param inComms Communications component of the operator.
 *  \throw Beagle::RunTimeException If an island is missing.
 */
void Island::TermSendOp::checkTransportSendTo(Communications& inComms) const
{
	Beagle_StackTraceBeginM();
	const std::set<std::string>& lTransportSendTo = inComms.getTransportSendTo();
	for(std::set<std::string>::const_iterator lItr = lTransportSendTo.begin(); lItr != lTransportSendTo.end(); ++lItr) {
		bool lFound = false;
		for(AddressesType::const_iterator lAddr = mAddresses.begin(); lAddr != mAddresses.end(); ++lAddr) {
			if(lAddr->first == *lItr) {
				lFound = true;
				break;
			}
		}
		if(!lFound) {
			throw Beagle_RunTimeExceptionM(std::string("'") + getName() + "' of island '" + inComms.getAddress() +
			                               "' does not send to island '" + *lItr + "', which a TransportSendOp of "
			                                                                       "the island sends to: in synchronous migration (ec.transport.sync), "
			                                                                       "island '" +
			                               *lItr + "' would wait for this island after it stops. Add "
			                                       "<SendTo address=\"" +
			                               *lItr + "\"/> to '" + getName() + "'!");
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief If termination has been requested, send "Terminate" to the SendTo islands.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 *  \throw Beagle::RunTimeException At the first call in synchronous mode, if a
 *    TransportSendOp sends to an island that this operator does not send to.
 */
void Island::TermSendOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mSync->getWrappedValue() && !mSendToChecked) {
		// Every operator is initialized now, including a TransportSendOp
		// initialized after this one.
		checkTransportSendTo(*Communications::find(ioContext.getSystem(), mCommsName, getName()));
		mSendToChecked = true;
	}
	SendOp::operate(ioDeme, ioContext);
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Checking if termination has been requested");
	if(ioContext.getContinueFlag()) return;
	const bool lSuccess = ioContext.isTerminationSuccessful();
	if(mSync->getWrappedValue()) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			std::string(lSuccess ? "Successful" : "Unsuccessful") +
				" termination has been detected; propagating termination request (synchronous migration)");
		sendToAll(Communications::stampMessage(ioContext.getGeneration(), ioContext.getDemeIndex(), "Terminate"),
		          ioContext);
	} else if(lSuccess) {
		if(mSendOnSuccess->getWrappedValue()) {
			Beagle_LogInfoM(
				ioContext.getSystem().getLogger(),
				"Successful termination has been detected; propagating termination request");
			sendToAll("Terminate", ioContext);
		} else {
			Beagle_LogInfoM(
				ioContext.getSystem().getLogger(),
				"Successful termination has been detected; termination request not propagated (see 'ec.term.sendonsuccess')");
		}
	} else {
		if(mSendOnFailure->getWrappedValue()) {
			Beagle_LogInfoM(
				ioContext.getSystem().getLogger(),
				"Unsuccessful termination has been detected; propagating termination request");
			sendToAll("Terminate", ioContext);
		} else {
			Beagle_LogInfoM(
				ioContext.getSystem().getLogger(),
				"Unsuccessful termination has been detected; termination will not be propagated (see 'ec.term.sendonfailure')");
		}
	}
	Beagle_StackTraceEndM();
}
