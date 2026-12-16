// RouletteT must instantiate under strict two-phase lookup (issue #3).

#include "doctest.h"

#include "Beagle/Core.hpp"

TEST_CASE("RouletteT selects by weight")
{
	Beagle::Randomizer              lRandomizer(1);
	Beagle::RouletteT<unsigned int> lRoulette;
	lRoulette.insert(1, 0.0);
	lRoulette.insert(2, 1.0);
	for(unsigned int i = 0; i < 100; ++i) CHECK(lRoulette.select(lRandomizer) == 2);
}
