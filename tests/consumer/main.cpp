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
