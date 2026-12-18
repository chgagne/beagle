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
 *  \file   beagle/HPC/SendProcessedToSupervisorOp.cpp
 *  \brief  Source code of the class HPC::SendProcessedToSupervisorOp.
 *  \author Felix-Antoine Fortin
 *  \author Maxime Girardin
 *  \author Yannick Morin-Rivest
 *  \author Mathieu Couillard
 *  $Revision: 1.3 $
 *  $Date: 2007/08/13 01:04:55 $
 */

#include "Beagle/HPC.hpp"

using namespace Beagle;

/*!
 *  \brief Construct the SendProcessedToSupervisorOp operator.
 *  \param inName Name of the operator.
 */
HPC::SendProcessedToSupervisorOp::SendProcessedToSupervisorOp(std::string inName) : Operator(inName) {}

/*!
 *  \brief Initialize the operator
 *  \param ioSystem Current system
 */
void HPC::SendProcessedToSupervisorOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mComm = castHandleT<HPC::MPICommunication>(ioSystem.getComponent("MPICommunication"));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Send the individuals that were modified during the current generation.
 *  \param ioDeme Current deme to execute the operator.
 *  \param ioContext Current context to execute the operator.
 *  \todo Check if this operator can be used with migration operator.
 *  This operator can only be used in a context where the size of the
 *  population remains constant for all generations.
 */
void HPC::SendProcessedToSupervisorOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	ProcessingBuffer::Handle lBuffer = castHandleT<ProcessingBuffer>(ioDeme.getMember("ProcessingBuffer"));
	Beagle_NonNullPointerAssertM(lBuffer);

	std::ostringstream lOutStream;

	PACC::XML::Streamer lStreamer(lOutStream);
	lStreamer.openTag("Population");
	for(unsigned int i = 0; i < lBuffer->size(); ++i)
		(*lBuffer)[i]->write(lStreamer,false);
	lStreamer.closeTag();

	mComm->send(uint2str(ioContext.getProcessedDeme()), "NbrProcessed", "Parent");
	mComm->send(lBuffer->getIndex().serialize(), "ProcessedIndex", "Parent");
	mComm->send(lOutStream.str(), "Processed", "Parent");

	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Evolver send deme to his supervisor")
	);

	Beagle_StackTraceEndM();
}

