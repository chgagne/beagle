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
 *  \file   Beagle/Island/TermReceiveOp.cpp
 *  \brief  Source code of class Island::TermReceiveOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

#include <set>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs the operator.
 *  \param inCommsName Name of the Communications component; can be set by the attribute `comms`.
 *  \param inName Name of the operator, used as its XML tag and as the
 *    recipient name of its messages.
 */
Island::TermReceiveOp::TermReceiveOp(const std::string& inCommsName, const std::string& inName) :
	EC::TerminationOp(inName),
	mCommsName(inCommsName)
{ }


/*!
 *  \brief Registers the parameters of the base class and `ec.transport.sync`.
 *  \param ioSystem Evolutionary system.
 */
void Island::TermReceiveOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::TerminationOp::registerParams(ioSystem);
	mSync = Communications::registerSyncParam(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the operator: puts its name on the do-not-purge list.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException If the Communications component is missing.
 */
void Island::TermReceiveOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::TerminationOp::init(ioSystem);
	Communications::find(ioSystem, mCommsName, getName())->doNotPurge(getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether another island has stopped.
 *  \param inDeme Current deme (not used).
 *  \param ioContext Evolutionary context.
 *  \return True if an island is known to have stopped, including (asynchronous
 *    mode) the sender of a "Terminate" taken now.
 *  \throw Beagle::RunTimeException If the System has no such Communications component.
 *
 *  Takes the operator's own messages first (see "Algorithm" in the class
 *  description), then looks at Communications::getStoppedAddresses(). Logs
 *  the first stopped island, in alphabetical order, at the info level.
 */
bool Island::TermReceiveOp::terminate(const Deme&, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Checking messages for termination request");
	Communications::Handle lComms = Communications::find(ioContext.getSystem(), mCommsName, getName());
	const bool             lSync = mSync->getWrappedValue();

	Communications::Message lMessage;
	while((!lSync || lComms->isMessageQueueValid()) &&
	      lComms->getNextMessage(getName(), lMessage, ioContext)) {
		// A synchronous Terminate carries a generation/deme stamp.
		unsigned int lGeneration = 0, lDeme = 0;
		std::string  lBody = lMessage.mBody;
		if(lSync) Communications::unstampMessage(lMessage.mBody, lGeneration, lDeme, lBody);
		if(lSync && (lBody == "Terminate")) {
			Beagle_LogBasicM(
				ioContext.getSystem().getLogger(),
				std::string("WARNING: '") + getName() + "' ignores the Terminate message from island '" +
					lMessage.mSender + "': in synchronous migration (ec.transport.sync), the recipient of "
									   "TermSendOp must be the TransportReceiveOp (its default; remove the recipient "
									   "attribute of its SendTo), otherwise this island waits for a migration message "
									   "that does not come and times out");
		} else if(lSync) {
			Beagle_LogDetailedM(
				ioContext.getSystem().getLogger(),
				std::string("Ignoring message '") + lMessage.mBody + "' from island '" + lMessage.mSender +
					"': in synchronous migration, termination comes with the migration messages");
		} else if(lMessage.mBody == "Terminate") {
			lComms->setStopped(lMessage.mSender);
		}
	}

	const std::set<std::string>& lStopped = lComms->getStoppedAddresses();
	if(!lStopped.empty()) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			std::string("Island '") + *lStopped.begin() + "' has stopped; termination requested");
		return true;
	}
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator: the attribute `comms`, if present.
 *  \param inIter XML iterator from which the operator is read.
 *  \param ioSystem Evolutionary system.
 */
void Island::TermReceiveOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::TerminationOp::readWithSystem(inIter, ioSystem);
	if(inIter->isDefined("comms")) mCommsName = inIter->getAttribute("comms");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator, with its attribute `comms`, into an XML stream.
 *  \param ioStreamer XML stream in which the operator is written.
 *  \param inIndent Whether XML output should be indented.
 */
void Island::TermReceiveOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("comms", mCommsName);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
