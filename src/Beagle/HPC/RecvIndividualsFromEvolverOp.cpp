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
 *  \file   beagle/HPC/RecvIndividualsFromEvolverOp.cpp
 *  \brief  Source code of the class HPC::RecvIndividualsFromEvolverOp.
 *  \author Felix-Antoine Fortin
 *  \author Maxime Girardin
 *  \author Yannick Morin-Rivest
 *  \author Mathieu Couillard
 *  $Revision: 1.5 $
 *  $Date: 2007/08/13 01:04:55 $
 */

#include "Beagle/HPC.hpp"


using namespace Beagle;

/*!
 *  \brief Construct the RecvIndividualsFromEvolverOp operator.
 *  \param inName Name of the operator.
 */
HPC::RecvIndividualsFromEvolverOp::RecvIndividualsFromEvolverOp(std::string inName) : Operator(inName) {}


/*!
 *  \brief Initialize the operator
 *  \param ioSystem Current system
 */
void HPC::RecvIndividualsFromEvolverOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mComm = castHandleT<HPC::MPICommunication>(ioSystem.getComponent("MPICommunication"));
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Receive a group of individuals to evaluate from the parent evolver node.
 *  \param ioDeme Current deme to evaluate the individus group.
 *  \param ioContext Current context of the evolution.
 */
void HPC::RecvIndividualsFromEvolverOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	std::string lPopulationString;

	mComm->receive(lPopulationString, "Individuals", "Parent");

	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Evaluator receive individuals from his parent evolver")
	);

	std::istringstream lInStream(lPopulationString);
	PACC::XML::Document lDocument(lInStream);
	ioDeme.readPopulation(lDocument.getFirstRoot(),ioContext);

	Beagle_StackTraceEndM();
}


