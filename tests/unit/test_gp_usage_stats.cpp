// GP::PrimitiveUsageStatsOp::cleanSerialized turns a serialized primitive into the
// label of the usage statistics: "<E value="0.5"/>" becomes "E value='0.5'". Since
// 4.0 the XML is written by pugixml (Beagle::XML), which writes "<X />" when it
// indents, and escapes element names that are not XML names (decision X5).

#include "doctest.h"

#include "Beagle/GP.hpp"

#include <string>

namespace
{

class UsageStatsProbe : public Beagle::GP::PrimitiveUsageStatsOp
{
public:
	std::string clean(const std::string& inString) { return cleanSerialized(inString); }
};

} // namespace

TEST_CASE("GP::PrimitiveUsageStatsOp::cleanSerialized labels primitives as before 4.0")
{
	UsageStatsProbe lProbe;
	CHECK(lProbe.clean("<X/>") == "X");
	CHECK(lProbe.clean("<X />") == "X");
	CHECK(lProbe.clean("<E value=\"0.5\"/>") == "E value='0.5'");
	CHECK(lProbe.clean("<E value=\"0.5\" />") == "E value='0.5'");
	CHECK(lProbe.clean("<_x0030_/>") == "0");
	CHECK(lProbe.clean("<_x002D_2.5 value=\"1\" />") == "-2.5 value='1'");
	CHECK(lProbe.clean("plain") == "plain");
	// Through a real primitive's serialize().
	Beagle::GP::TokenT<Beagle::Double> lToken("1", Beagle::Double(1.0));
	CHECK(lProbe.clean(lToken.serialize()) == "1");
}
