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
 *  \file   beagle/Distrib/Master/src/EnvironmentManager.cpp
 *  \brief  Source code of class EnvironmentManager.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Marc Dubreuil <mdubreuil@gmail.com>
 *  $Revision: 1.6 $
 *  $Date: 2007/10/02 14:56:36 $
 */

#include "Beagle/Master.hpp"

using namespace Beagle;
using namespace Beagle::Distrib;


/*!
 *  \brief Read a XMLNode of the environment.
 *  \param inRootNode Handle to the root node of the environment.
 *  \param ioDeme Current deme of the environment.
 *  \param ioContext Context of the evolution.
 */
void Master::EnvironmentManager::readEnvironment(PACC::XML::ConstIterator inRootNode,
        Beagle::Deme& ioDeme,
        Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();

	ioDeme.readMembers(inRootNode, ioContext);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Write in a XMLStreamer the environment.
 *  \param ioStreamer The deme's environment will be added to the streamer's end.
 *  \param ioDeme Current deme of the environment.
 *  \param ioContext Context of the evolution.
 */
void Master::EnvironmentManager::writeEnvironment(PACC::XML::Streamer& ioStreamer,
        Beagle::Deme& ioDeme,
        Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();

	ioStreamer.insertAttribute("dist", "no");   //distribute the environment
	ioDeme.writeMembers(ioStreamer);

	Beagle_StackTraceEndM();
}


void Master::EnvironmentManager::setAsEnvManager() const
{
	Beagle_StackTraceBeginM();

	if(Master::EvolClient::getSingleton() != NULL) {
		Master::EvolClient::getSingleton()->setEnvManager(Handle(this));
	}
	if(Master::EvalClient::getSingleton() != NULL) {
		Master::EvalClient::getSingleton()->setEnvManager(Handle(this));
	}

	Beagle_StackTraceEndM();
}

