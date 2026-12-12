// Characterization test: the sequence produced by Beagle::Randomizer for a
// fixed seed, as of the 2017 code (Mersenne Twister in PACC::Randomizer).
// The expected values were recorded from the current code (2026-12-11).

#include "doctest.h"

#include "Beagle/Core.hpp"

TEST_CASE("Randomizer: seed 1 gives the recorded first 5 doubles and 5 integers in [0,100)")
{
	Beagle::Randomizer lRandomizer(1);

	// rollUniform() draws in [0,1); exact equality, the values are recorded bit for bit.
	const double lDoubles[5] = {
		0.41702199843712151,
		0.99718480813317001,
		0.72032448928803205,
		0.93255736120045185,
		0.00011438108049333096
	};
	for(unsigned int i=0; i<5; ++i) {
		CAPTURE(i);
		CHECK(lRandomizer.rollUniform() == lDoubles[i]);
	}

	// rollInteger(0,99) draws in [0,99], that is [0,100).
	const unsigned long lIntegers[5] = {9, 75, 5, 79, 64};
	for(unsigned int i=0; i<5; ++i) {
		CAPTURE(i);
		CHECK(lRandomizer.rollInteger(0, 99) == lIntegers[i]);
	}
}
