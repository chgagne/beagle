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
 *  \file   beagle/Coev/src/TermBroadcastOp.cpp
 *  \brief  Source code of class TermBroadcastOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2007/08/10 20:32:20 $
 */

#include "Beagle/Coev.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a co-evolution broadcast termination stop operator.
 *  \param inName Name of the operator.
 */
Coev::TermBroadcastOp::TermBroadcastOp(std::string inName) :
		EC::TerminationOp(inName)
{ }


/*!
 *  \brief Initialize the operator: register its System with the Coev::Exchange of the System.
 *  \param ioSystem System of the population.
 *  \throw Beagle::RunTimeException If the System has no Coev::Exchange component.
 */
void Coev::TermBroadcastOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::TerminationOp::init(ioSystem);
	Component::Handle lComponent = ioSystem.haveComponent("Coev-Exchange");
	mExchange = castHandleT<Exchange>(lComponent);
	if(mExchange == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution operator '")+getName()+
		                               "' found no Coev::Exchange named 'Coev-Exchange' in its System: "
		                               "add a Coev::Exchange to the System (System::addComponent) "
		                               "of every population before initializing the evolver!");
	}
	mExchange->registerSystem(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Broadcast and receive termination criterion value along the running threads.
 *  \param ioContext Actual evolution context.
 *  \return True if the ending criterion is broadcasted, false if not.
 */
bool Coev::TermBroadcastOp::terminate(const Deme&, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mExchange == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("termination operator '")+getName()+
		                               "' has no Coev::Exchange: it must be initialized (init) first!");
	}
	const bool lTermReached = mExchange->broadcastTermination(ioContext.getContinueFlag() == false);

	if(lTermReached) {
		Beagle_LogInfoM(
		    ioContext.getSystem().getLogger(),
		    "Termination criterion broadcasted/received"
		);
	} else {
		Beagle_LogTraceM(
		    ioContext.getSystem().getLogger(),
		    "No termination criterion broadcasted"
		);
	}
	return lTermReached;
	Beagle_StackTraceEndM();
}


