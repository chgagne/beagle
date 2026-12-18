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
 *  \brief Constructs the operator, with no destination.
 *  \param inCommsName Name of the Communications component; can be set by the attribute `comms`.
 *  \param inName Name of the operator, used as its XML tag.
 *
 *  `SendTo` entries without a recipient get getDefaultRecipient(), which
 *  depends on `ec.transport.sync`.
 */
Island::TermSendOp::TermSendOp(const std::string& inCommsName,
                               const std::string& inName) :
	SendOp(inCommsName, std::string(), inName),
	mSendToChecked(false)
{ }


/*!
 *  \brief Returns the default recipient, which depends on the migration mode.
 *  \return "Island-TransportReceiveOp" in synchronous mode,
 *    "Island-TermReceiveOp" otherwise (also before registerParams()).
 */
std::string Island::TermSendOp::getDefaultRecipient() const
{
	if((mSync != NULL) && mSync->getWrappedValue()) return "Island-TransportReceiveOp";
	return "Island-TermReceiveOp";
}


/*!
 *  \brief Registers `ec.term.sendonsuccess`, `ec.term.sendonfailure` and `ec.transport.sync`.
 *  \param ioSystem Evolutionary system.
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
 *  \brief Initializes the operator and, in synchronous mode, checks its destinations.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException If SendOp::init() fails, or in synchronous
 *    mode if a TransportSendOp initialized before sends to an island that
 *    this operator does not send to.
 *
 *  Also resets the flag that makes the first operate() check again.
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
 *  \brief Checks that this operator sends to every island that a TransportSendOp
 *    initialized so far sends to.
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
 *  \brief If termination has been requested, sends "Terminate" to the `SendTo` islands.
 *  \param ioDeme Current deme.
 *  \param ioContext Evolutionary context; its continue flag, termination
 *    success flag, generation and deme index are used.
 *  \throw Beagle::RunTimeException At the first call in synchronous mode, if a
 *    TransportSendOp sends to an island that this operator does not send to.
 *
 *  Calls SendOp::operate() (warnings), then sends as described in the class
 *  description, logging the decision at the info level.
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
