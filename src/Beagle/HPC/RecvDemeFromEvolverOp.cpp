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
 *  \file   beagle/HPC/RecvDemeFromEvolverOp.cpp
 *  \brief  Source code of the class HPC::RecvDemeFromEvolverOp.
 *  \author Felix-Antoine Fortin
 *  \author Maxime Girardin
 *  \author Yannick Morin-Rivest
 *  \author Mathieu Couillard
 *  $Revision: 1.4 $
 *  $Date: 2007/08/13 00:57:45 $
 */

#include "Beagle/HPC.hpp"


using namespace Beagle;

/*!
 *  \brief Construct the RecvDemeFromEvolverOp evaluation operator.
 *  \param inName Name of the operator.
 */
HPC::RecvDemeFromEvolverOp::RecvDemeFromEvolverOp(std::string inName) : EvaluationOp(inName) {}

/*!
 *  \brief
 */
Fitness::Handle HPC::RecvDemeFromEvolverOp::evaluate(Individual& inIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Initialize the operator
 *  \param ioSystem Current system
 */
void HPC::RecvDemeFromEvolverOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mComm = castHandleT<HPC::MPICommunication>(ioSystem.getComponent("MPICommunication"));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Receive a deme content from an evolver node.
 *  \param ioDeme Deme to update by the receive deme.
 *  \param ioContext Current context of the evolution.
 */
void HPC::RecvDemeFromEvolverOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	std::string lNbrProcessed;
	std::string lDemeString;

	mComm->receive(lNbrProcessed, "NbrProcessed", "Child", ioContext.getDemeIndex());
	mComm->receive(lDemeString, "Deme", "Child", ioContext.getDemeIndex());

	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Supervisor receive deme from his ")+
		uint2ordinal(ioContext.getDemeIndex()+1)+std::string(" evolver")
	);

	prepareStats(ioDeme,ioContext);
	std::istringstream lInStream(lDemeString);
	PACC::XML::Document lDocument(lInStream);

	ioDeme.readPopulation(lDocument.getFirstRoot(), ioContext);

	updateStats(str2uint(lNbrProcessed), ioContext);
	updateHallOfFameWithDeme(ioDeme,ioContext);

	Beagle_StackTraceEndM();
}

