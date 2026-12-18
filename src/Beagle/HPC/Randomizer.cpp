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
 *  \file   beagle/HPC/Randomizer.cpp
 *  \brief  Source code of class Randomizer.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Felix-Antoine Fortin
 *  $Revision: 1.1 $
 *  $Date: 2007/09/13 13:17:43 $
 */

#include "Beagle/HPC.hpp"

using namespace std;
using namespace Beagle;


/*!
 *  \brief Construct a randomizer.
 *  \param inSeed Random number generator seed, can be overwritten by the registered seed.
 */
HPC::Randomizer::Randomizer(unsigned long inSeed) : Beagle::Randomizer(inSeed)
{ }


/*!
 *  \brief Initialize the HPC Randomizer. 
 *  \param ioSystem Evolutionary system.
 *  This Randomizer initialization is based on the type of the node. 
 *  If the node is a Supervisor, the Randomizer is initialised with
 *  the init function of Beagle::Randomizer. The Randomizer then 
 *  generate a seed for each of its Evolver childs. Those seeds are
 *  then sent via MPI to each Evolver. 
 *  If the node is an Evolver, the node wait to receive its seed from
 *  the supervisor. It then initialise its on generator with this seed.
 *  This method guarantee experiments repetability with only one seed. 
 *  Since the Evolver's seeds are generated with the Supervisor Randomizer,
 *  only one seed is needed to firstly initialised the Supervisor Randomizer.
 */
void HPC::Randomizer::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	MPICommunication::Handle lMPI = castHandleT<MPICommunication>(ioSystem.getComponent("MPICommunication"));
	
	if(!lMPI->isInitialized()){
		lMPI->init(ioSystem);
		lMPI->setInitializedFlag(true);
	}
	
	const string& lNodeType = lMPI->getNodeType();
	if(lNodeType == "Supervisor"){
		Beagle::Randomizer::init(ioSystem);
		for(unsigned int i = 0; i < lMPI->getNbrOfRelation("Child"); ++i){
			std::string lSeedStr = uint2str(rollInteger());
			lMPI->send(lSeedStr, "Seed", "Child", i);
		}
	} else if(lNodeType == "Evolver"){
		std::string lSeedStr;
		lMPI->receive(lSeedStr, "Seed", "Parent");
		unsigned long lSeed = str2uint(lSeedStr);
		seed(lSeed);
		mSeed = lSeed;
	
		Beagle_LogBasicM(
		  ioSystem.getLogger(),
		  std::string("Randomizer seed used: ")+uint2str(mSeed)
		);
	}

	Beagle_StackTraceEndM();
}
