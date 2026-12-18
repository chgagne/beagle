/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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

// Minimal consumer of the installed (or add_subdirectory'ed) Open BEAGLE.
#include <iostream>
#include "Beagle/Coev.hpp"
#include "Beagle/Island.hpp"
#ifdef CONSUMER_MPI
#include "Beagle/IslandMPI.hpp"
#endif

int main()
{
	Beagle::System lSystem;
	// One Coev symbol, so that the exported Beagle::Coev target is linked.
	Beagle::Coev::Exchange::Handle lExchange = new Beagle::Coev::Exchange(2);
	lSystem.addComponent(lExchange);
	// One Island symbol, so that the exported Beagle::Island target is linked.
	lSystem.addComponent(new Beagle::Island::TransportComponent);
#ifdef CONSUMER_MPI
	// One IslandMPI symbol (no MPI call: the program is run without mpiexec).
	lSystem.addComponent(new Beagle::Island::CommunicationsMPI);
#endif
	std::cout << "BEAGLE_VERSION " << BEAGLE_VERSION << std::endl;
	return 0;
}
