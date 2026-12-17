// Core runtime fixes of Phase 10 PR D (group core-run), one section per fix.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/GP.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

TEST_CASE("wrapString: a text made only of blanks becomes empty instead of throwing")
{
	std::string lText = "   \t ";
	CHECK_NOTHROW(Beagle::wrapString(lText, 10));
	CHECK(lText.empty());
}

TEST_CASE("wrapString: an empty line of the text is kept")
{
	std::string lText = "first\n\nthird";
	Beagle::wrapString(lText, 80);
	CHECK(lText == "first\n\nthird");
	// The newline that follows a break inserted at a blank is still swallowed.
	std::string lWrapped = "aaaa  \nbbbb";
	Beagle::wrapString(lWrapped, 4);
	CHECK(lWrapped == "aaaa\nbbbb");
}
