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

// Characterization test: XML serialization of Beagle wrapper types and of a
// FltVec::FloatVector genotype, through Beagle::XML::Streamer, as of the 2017 code.
// The expected string was recorded from the current code (2026-12-11), and again
// when pugixml became the writer (4.0, see kRecordedXML).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/FltVec.hpp"

#include <sstream>
#include <string>

namespace
{

// Open BEAGLE 4.0 (decision X2): written by pugixml through Beagle::XML. The 2017
// string, recorded with PACC::XML::Streamer, was
//   "\n<Values>\n  <Float>\n    3.25\n  </Float>\n  <Int>\n    -42\n  </Int>\n"
//   "  <Bool>\n    1\n  </Bool>\n  <String>\n    OpenBEAGLE\n  </String>\n"
//   "  <Genotype type=\"FltVec-FloatVector\" size=\"3\">\n    1.5;-0.25;2\n"
//   "  </Genotype>\n</Values>"
// The two are equal as XML trees (tests/tools/xml-tree-equal.py): only the layout differs.
const char* const kRecordedXML =
	"<Values>\n"
	"  <Float>3.25</Float>\n"
	"  <Int>-42</Int>\n"
	"  <Bool>1</Bool>\n"
	"  <String>OpenBEAGLE</String>\n"
	"  <Genotype type=\"FltVec-FloatVector\" size=\"3\">1.5;-0.25;2</Genotype>\n"
	"</Values>\n";

struct Values
{
	Beagle::Float               mFloat;
	Beagle::Int                 mInt;
	Beagle::Bool                mBool;
	Beagle::String              mString;
	Beagle::FltVec::FloatVector mVector;
};

Values makeValues()
{
	Values lValues;
	lValues.mFloat = 3.25f;
	lValues.mInt = -42;
	lValues.mBool = true;
	lValues.mString = std::string("OpenBEAGLE");
	lValues.mVector.resize(3);
	lValues.mVector[0] = 1.5;
	lValues.mVector[1] = -0.25;
	lValues.mVector[2] = 2.0;
	return lValues;
}

void writeTagged(Beagle::XML::Streamer& ioStreamer, const char* inTag, const Beagle::Object& inObject)
{
	ioStreamer.openTag(inTag);
	inObject.write(ioStreamer, true);
	ioStreamer.closeTag();
}

std::string serialize(const Values& inValues)
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	lStreamer.openTag("Values");
	writeTagged(lStreamer, "Float", inValues.mFloat);
	writeTagged(lStreamer, "Int", inValues.mInt);
	writeTagged(lStreamer, "Bool", inValues.mBool);
	writeTagged(lStreamer, "String", inValues.mString);
	inValues.mVector.write(lStreamer, true);
	lStreamer.closeTag();
	return lOSS.str();
}

} // namespace

TEST_CASE("Float, Int, Bool, String and a FltVec::FloatVector of 3 values serialize to the recorded XML string")
{
	CHECK(serialize(makeValues()) == std::string(kRecordedXML));
}

TEST_CASE("Reading that XML back yields equal objects")
{
	std::istringstream         lISS(kRecordedXML);
	Beagle::XML::Document      lDocument(lISS);
	Beagle::XML::ConstIterator lRoot = lDocument.getFirstDataTag();
	REQUIRE(lRoot);
	REQUIRE(lRoot->getValue() == "Values");

	Values                     lRead;
	Beagle::XML::ConstIterator lChild = lRoot->getFirstChild();
	REQUIRE(lChild);
	CHECK(lChild->getValue() == "Float");
	lRead.mFloat.read(lChild->getFirstChild());
	++lChild;
	REQUIRE(lChild);
	CHECK(lChild->getValue() == "Int");
	lRead.mInt.read(lChild->getFirstChild());
	++lChild;
	REQUIRE(lChild);
	CHECK(lChild->getValue() == "Bool");
	lRead.mBool.read(lChild->getFirstChild());
	++lChild;
	REQUIRE(lChild);
	CHECK(lChild->getValue() == "String");
	lRead.mString.read(lChild->getFirstChild());
	++lChild;
	REQUIRE(lChild);
	CHECK(lChild->getValue() == "Genotype");
	Beagle::Context lContext;
	lRead.mVector.readWithContext(lChild, lContext);
	++lChild;
	CHECK(!lChild);

	const Values lExpected = makeValues();
	CHECK(lRead.mFloat.isEqual(lExpected.mFloat));
	CHECK(lRead.mInt.isEqual(lExpected.mInt));
	CHECK(lRead.mBool.isEqual(lExpected.mBool));
	CHECK(lRead.mString.isEqual(lExpected.mString));
	CHECK(lRead.mVector.isEqual(lExpected.mVector));
	REQUIRE(lRead.mVector.size() == 3);
	CHECK(lRead.mVector[0] == 1.5);
	CHECK(lRead.mVector[1] == -0.25);
	CHECK(lRead.mVector[2] == 2.0);
	CHECK(lRead.mString.getWrappedValue() == "OpenBEAGLE");
	// The read objects serialize to the same string again.
	CHECK(serialize(lRead) == std::string(kRecordedXML));
}
