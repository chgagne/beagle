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
 *  \file   Beagle/Island/TransportSendOp.cpp
 *  \brief  Source code of class Island::TransportSendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#include "Beagle/Island.hpp"

#include <cmath>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

using namespace Beagle;


/*!
 *  \brief Construct TransportSendOp (random selection of the emigrants).
 *  \param inCommsName Name of the Communications component.
 *  \param inTransCompName Name of the TransportComponent.
 *  \param inDefaultRecipient Recipient of the SendTo entries that name none.
 *  \param inName Name of this operator.
 */
Island::TransportSendOp::TransportSendOp(const std::string& inCommsName,
                                         const std::string& inTransCompName,
                                         const std::string& inDefaultRecipient,
                                         const std::string& inName) :
	SendOp(inCommsName, inDefaultRecipient, inName),
	mSelectionOp(new EC::SelectRandomOp),
	mTransCompName(inTransCompName)
{ }


/*!
 *  \brief Construct TransportSendOp with a selection operator.
 *  \param inSelectionOp Selection operator used to select individuals to send.
 *  \param inCommsName Name of the Communications component.
 *  \param inTransCompName Name of the TransportComponent.
 *  \param inDefaultRecipient Recipient of the SendTo entries that name none.
 *  \param inName Name of this operator.
 */
Island::TransportSendOp::TransportSendOp(EC::SelectionOp::Handle inSelectionOp,
                                         const std::string&      inCommsName,
                                         const std::string&      inTransCompName,
                                         const std::string&      inDefaultRecipient,
                                         const std::string&      inName) :
	SendOp(inCommsName, inDefaultRecipient, inName),
	mSelectionOp(inSelectionOp),
	mTransCompName(inTransCompName)
{ }


/*!
 *  \brief TransportSendOp destructor.
 */
Island::TransportSendOp::~TransportSendOp()
{ }


/*!
 *  \brief Register TransportSendOp's parameters (and those of its selection operator).
 *  \param ioSystem Reference to the evolutionary system.
 */
void Island::TransportSendOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SendOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Interval between each transport send, in number of generations. ";
		lOSS << "An interval of 0 disables send.";
		Register::Description lDescription(
			"Interval between send transportations",
			"UInt",
			"1",
			lOSS.str());
		mTransportInterval = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.transport.sendinterval", new UInt(1), lDescription));
	}
	{
		Register::Description lDescription(
			"Proportion to transport",
			"Float",
			"0.05",
			"Proportion of the deme to send, rounded up (sent individuals are not removed from the deme)");
		mProportionToSend = castHandleT<Float>(
			ioSystem.getRegister().insertEntry("ec.transport.send", new Float(0.05f), lDescription));
	}
	mSync = Communications::registerSyncParam(ioSystem);
	if(mSelectionOp != NULL) mSelectionOp->registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initialize the operator and its selection operator.
 *  \param ioSystem Reference to the evolutionary system.
 *  \throw Beagle::RunTimeException If the Communications component is missing.
 *
 *  The selection operator's parameters are registered again here, in case it
 *  was read (attribute \c select) after registerParams() was called; the
 *  register returns the entries already present.
 */
void Island::TransportSendOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SendOp::init(ioSystem);
	// For TermSendOp's check (synchronous migration).
	Communications::Handle lComms = Communications::find(ioSystem, mCommsName, getName());
	for(AddressesType::const_iterator lItr = mAddresses.begin(); lItr != mAddresses.end(); ++lItr) {
		lComms->addTransportSendTo(lItr->first);
	}
	if(mSelectionOp != NULL) {
		mSelectionOp->registerParams(ioSystem);
		mSelectionOp->init(ioSystem);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Send emigrants to every SendTo island.
 *  \param ioDeme Reference to the deme on which the operation takes place.
 *  \param ioContext Evolutionary context of the operation.
 */
void Island::TransportSendOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	const unsigned int lTransportInterval = mTransportInterval->getWrappedValue();
	if((lTransportInterval == 0) || (ioContext.getGeneration() == 0)) return;
	if((ioContext.getGeneration() % lTransportInterval) != 0) return;
	const bool lSync = mSync->getWrappedValue();

	Individual::Bag lBag;
	if(ioDeme.empty()) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			"WARNING: There are no individuals in the deme, unable to transport any individuals");
		if(!lSync) return;
	} else {
		const unsigned int lNumberToSend =
			static_cast<unsigned int>(std::ceil(mProportionToSend->getWrappedValue() * ioDeme.size()));
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			std::string("Selecting ") + uint2str(lNumberToSend) + " individuals for transportation from " +
				uint2ordinal(ioContext.getDemeIndex() + 1) + " deme using '" + mSelectionOp->getName() + "'");
		std::vector<unsigned int> lIndices;
		if(lNumberToSend > 0) {
			const unsigned int lOldSelectionIndex = ioContext.getSelectionIndex();
			ioContext.setSelectionIndex(0);
			mSelectionOp->selectManyIndividuals(lNumberToSend, ioDeme, ioContext, lIndices);
			ioContext.setSelectionIndex(lOldSelectionIndex);
			// Convert the selection table with the number actually selected, which
			// may be lower than requested.
			const unsigned int lNumberSelected = std::accumulate(lIndices.begin(), lIndices.end(), 0u);
			mSelectionOp->convertToList(lNumberSelected, lIndices);
			if(lNumberSelected < lNumberToSend) {
				Beagle_LogBasicM(
					ioContext.getSystem().getLogger(),
					std::string("WARNING: '") + mSelectionOp->getName() + "' selected " + uint2str(lNumberSelected) +
						" individuals of the " + uint2str(lNumberToSend) + " requested; sending " + uint2str(lNumberSelected));
			}
			Beagle::randomShuffle(lIndices.begin(), lIndices.end(), ioContext.getSystem().getRandomizer());
		}

		// Record the emigrants' slots for TransportReceiveOp
		TransportComponent::Handle lTransComp =
			castHandleT<TransportComponent>(ioContext.getSystem().getComponent(mTransCompName));
		lTransComp->insertIndices(lIndices, ioContext.getDemeIndex());

		lBag.resize(lIndices.size());
		for(unsigned int i = 0; i < lIndices.size(); i++) {
			lBag[i] = ioDeme[lIndices[i]];
		}
	}

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Transporting ") + uint2str((unsigned int)lBag.size()) + " individuals");
	send(lBag, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Read the operator: attributes \c comms and \c select, and the \c <SendTo> children.
 *  \param inIter XML iterator from which the operator is read.
 *  \param ioSystem Evolutionary system.
 */
void Island::TransportSendOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	SendOp::readWithSystem(inIter, ioSystem);
	if(inIter->isDefined("select")) {
		const std::string       lSelectOpName = inIter->getAttribute("select");
		Operator::Alloc::Handle lSelectOpAlloc =
			castHandleT<Operator::Alloc>(ioSystem.getFactory().getAllocator(lSelectOpName));
		if(lSelectOpAlloc == NULL) {
			std::ostringstream lOSS;
			lOSS << "Operator '" << lSelectOpName << "' not found in factory!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		mSelectionOp = castHandleT<EC::SelectionOp>(lSelectOpAlloc->allocate());
		mSelectionOp->setName(ioSystem.getFactory().resolveTypeName(lSelectOpName));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Send the individuals, as one serialized bag, to all SendTo addresses
 *    (stamped with the generation and deme in synchronous mode).
 *  \param inIndividuals Individuals to send.
 *  \param ioContext Evolutionary context of the operation.
 */
void Island::TransportSendOp::send(const Individual::Bag& inIndividuals, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mSync->getWrappedValue()) {
		sendToAll(Communications::stampMessage(ioContext.getGeneration(), ioContext.getDemeIndex(),
		                                       inIndividuals.serialize()),
		          ioContext);
	} else {
		sendToAll(inIndividuals.serialize(), ioContext);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Write the operator into an XML stream.
 *  \param ioStreamer XML stream in which the operator is written.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Writes attributes \c comms and \c select, and the \c <SendTo> children.
 */
void Island::TransportSendOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	ioStreamer.insertAttribute("comms", mCommsName);
	if(mSelectionOp != NULL) {
		ioStreamer.insertAttribute("select", mSelectionOp->getName());
	}
	writeAddresses(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
