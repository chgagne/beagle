// Minimal consumer of the installed (or add_subdirectory'ed) Open BEAGLE.
#include <iostream>
#include "Beagle/Coev.hpp"
#include "Beagle/Island.hpp"

int main()
{
	Beagle::System lSystem;
	// One Coev symbol, so that the exported Beagle::Coev target is linked.
	Beagle::Coev::Exchange::Handle lExchange = new Beagle::Coev::Exchange(2);
	lSystem.addComponent(lExchange);
	// One Island symbol, so that the exported Beagle::Island target is linked.
	lSystem.addComponent(new Beagle::Island::TransportComponent);
	std::cout << "BEAGLE_VERSION " << BEAGLE_VERSION << std::endl;
	return 0;
}
