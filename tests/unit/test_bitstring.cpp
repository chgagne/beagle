// BitStr::BitString::swap exchanges two bits (it used to call itself forever).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/BitStr.hpp"

TEST_CASE("BitString::swap exchanges two bits")
{
	Beagle::BitStr::BitString lBits;
	lBits.resize(4);
	lBits[0] = true;
	lBits[1] = false;
	lBits[2] = false;
	lBits[3] = true;

	lBits.swap(0, 1);
	CHECK(lBits[0] == false);
	CHECK(lBits[1] == true);
	CHECK(lBits[2] == false);
	CHECK(lBits[3] == true);

	lBits.swap(2, 2);
	CHECK(lBits[0] == false);
	CHECK(lBits[1] == true);
	CHECK(lBits[2] == false);
	CHECK(lBits[3] == true);
}
