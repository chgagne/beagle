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
 *  \file   beagle/HPC/SendFitnessToEvolverOp.cpp
 *  \brief  Source code of the class HPC::SendFitnessToEvolverOp.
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
 *  \brief Construct the SendFitnessToEvolverOp operator.
 *  \param inName Name of the operator.
 */
HPC::SendFitnessToEvolverOp::SendFitnessToEvolverOp(std::string inName) : Operator(inName) {}


/*!
 *  \brief Initialize the operator
 *  \param ioSystem Current system
 */
void HPC::SendFitnessToEvolverOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mComm = castHandleT<HPC::MPICommunication>(ioSystem.getComponent("MPICommunication"));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Send fitness of an individuals group to evolver node.
 *  \param ioDeme Current deme to execute the operator.
 *  \param ioContext Current context to execute the operator.
 */
void HPC::SendFitnessToEvolverOp::operate(Deme& ioDeme, Context& ioContext)
{	
	std::ostringstream lOutStream;
	PACC::XML::Streamer lStreamer(lOutStream);
	lStreamer.openTag("Bag",false);
	for(unsigned int i = 0; i < ioDeme.size(); ++i){
		ioDeme[i]->getFitness()->write(lStreamer,false);
	}
	lStreamer.closeTag();
	mComm->send(lOutStream.str(), "Fitness", "Parent");
	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Evaluator send fitness to his evolver")
	);
}

