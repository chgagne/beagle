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
 *  \file   beagle/HPC/SendDemeToEvolverOp.cpp
 *  \brief  Source code of the class HPC::SendDemeToEvolverOp.
 *  \author Felix-Antoine Fortin
 *  \author Maxime Girardin
 *  \author Yannick Morin-Rivest
 *  \author Mathieu Couillard
 *  $Revision: $
 *  $Date:  $
 */

#include "Beagle/HPC.hpp"

using namespace Beagle;

/*!
 *  \brief Construct the SendDemeToEvolverOp operator.
 *  \param inName Name of the operator.
 */
HPC::SendDemeToEvolverOp::SendDemeToEvolverOp(std::string inName) : Operator(inName) {}

/*!
 *  \brief Initialize the operator
 *  \param ioSystem Current system
 */
void HPC::SendDemeToEvolverOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mComm = castHandleT<HPC::MPICommunication>(ioSystem.getComponent("MPICommunication"));
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Distribute demes to evolver nodes.
 *  \param ioDeme Current deme to execute the operator.
 *  \param ioContext Current context to execute the operator.
 */
void HPC::SendDemeToEvolverOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	unsigned int lChild = ioContext.getDemeIndex();

	std::ostringstream lOutStream;
	PACC::XML::Streamer lStreamer(lOutStream);
	ioDeme.write(lStreamer, false);

	mComm->send(lOutStream.str(), "Deme", "Child", lChild);

	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Send ") + uint2ordinal(ioContext.getDemeIndex()) + " deme to his " + uint2ordinal(lChild) + " evolver"
	);
	Beagle_StackTraceEndM();
}
