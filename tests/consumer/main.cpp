// Minimal consumer of the installed (or add_subdirectory'ed) Open BEAGLE.
#include <iostream>
#include "Beagle/GP.hpp"

int main()
{
	Beagle::System lSystem;
	std::cout << "BEAGLE_VERSION " << BEAGLE_VERSION << std::endl;
	return 0;
}
