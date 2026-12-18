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
 *  \file   Beagle/Coev/TermBroadcastOp.cpp
 *  \brief  Source code of class Coev::TermBroadcastOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Coev.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the co-evolution termination rendezvous operator.
 *  \param inName Name of the operator.
 */
Coev::TermBroadcastOp::TermBroadcastOp(std::string inName) :
	EC::TerminationOp(inName)
{ }


/*!
 *  \brief Initializes the operator: registers its System with the Coev::Exchange of the System.
 *  \param ioSystem System of the population; registered in the termination rendezvous.
 *  \throw Beagle::RunTimeException If the System has no Coev::Exchange component, or if its
 *    population has more than one deme (see Coev::Exchange::checkOneDeme).
 *
 *  Calls Beagle::EC::TerminationOp::init, Coev::Exchange::find,
 *  Coev::Exchange::checkOneDeme and Coev::Exchange::registerSystem, in that order.
 */
void Coev::TermBroadcastOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::TerminationOp::init(ioSystem);
	mExchange = Exchange::find(ioSystem, getName());
	Exchange::checkOneDeme(ioSystem, getName());
	mExchange->registerSystem(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Takes part in the termination rendezvous of the co-evolution.
 *  \param inDeme Deme of the population, unused.
 *  \param ioContext Evolutionary context; its continue flag tells whether this
 *    population reached its own criterion.
 *  \return True if any population of the co-evolution reached its criterion
 *    in this generation.
 *  \throw Beagle::RunTimeException If the operator is not initialized, or if the
 *    exchange is aborted (see Coev::Exchange::broadcastTermination).
 *
 *  Waits for every registered population; see the class description.
 */
bool Coev::TermBroadcastOp::terminate(const Deme&, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mExchange == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("termination operator '") + getName() +
		                               "' has no Coev::Exchange: it must be initialized (init) first!");
	}
	const bool lTermReached = mExchange->broadcastTermination(ioContext.getContinueFlag() == false);

	if(lTermReached) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			"Termination criterion broadcasted/received");
	} else {
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			"No termination criterion broadcasted");
	}
	return lTermReached;
	Beagle_StackTraceEndM();
}
