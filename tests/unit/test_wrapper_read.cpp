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

// Reading register values (Phase 10 ruling 4h, ledger coreA-07): WrapperT and
// ArrayT reject malformed and out-of-range values instead of reading 0, the
// maximum of an unsigned type or the leading digits.

#include "doctest.h"

#include "Beagle/Core.hpp"

#include <sstream>
#include <string>

namespace
{

template <class W>
W readValue(const std::string& inText)
{
	Beagle::XML::Node lNode(inText, Beagle::XML::eString);
	W                 lValue;
	lValue.read(Beagle::XML::ConstIterator(&lNode));
	return lValue;
}

template <class W>
std::string messageOf(const std::string& inText)
{
	try {
		readValue<W>(inText);
	} catch(Beagle::IOException& inException) {
		return inException.getMessage();
	}
	return "";
}

} // namespace

TEST_CASE("Integer wrappers reject malformed and out-of-range values")
{
	CHECK(readValue<Beagle::Int>("42").getWrappedValue() == 42);
	CHECK(readValue<Beagle::Int>(" -7 ").getWrappedValue() == -7);
	CHECK(readValue<Beagle::UInt>("4294967295").getWrappedValue() == 4294967295u);
	CHECK(readValue<Beagle::Int>("").getWrappedValue() == 0);
	CHECK_THROWS_AS(readValue<Beagle::Int>("abc"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::Int>("1e3"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::Int>("12x"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::Int>("1 2"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::UInt>("-1"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::UInt>("5000000000"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::Short>("40000"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::ULong>("-3"), Beagle::IOException);
}

TEST_CASE("The error names the value and the type")
{
	const std::string lMessage = messageOf<Beagle::UInt>("-1");
	CHECK(lMessage.find("'-1'") != std::string::npos);
	CHECK(lMessage.find("UInt") != std::string::npos);
}

TEST_CASE("Floating-point wrappers read a number and nothing else")
{
	CHECK(readValue<Beagle::Double>("1e3").getWrappedValue() == 1000.0);
	CHECK(readValue<Beagle::Double>("-0.25").getWrappedValue() == -0.25);
	CHECK(readValue<Beagle::Float>("0.5").getWrappedValue() == 0.5f);
	CHECK_THROWS_AS(readValue<Beagle::Double>("abc"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::Double>("0.5abc"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::Float>("1e400"), Beagle::IOException);
}

TEST_CASE("Bool reads 0, 1, false and true")
{
	CHECK(readValue<Beagle::Bool>("1").getWrappedValue() == true);
	CHECK(readValue<Beagle::Bool>("0").getWrappedValue() == false);
	CHECK(readValue<Beagle::Bool>("true").getWrappedValue() == true);
	CHECK(readValue<Beagle::Bool>("false").getWrappedValue() == false);
	CHECK(readValue<Beagle::Bool>(" true ").getWrappedValue() == true);
	CHECK_THROWS_AS(readValue<Beagle::Bool>("yes"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::Bool>("2"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::Bool>("true1"), Beagle::IOException);
}

TEST_CASE("String reads the whole text and Char its first character")
{
	// A string reads the whole text without the blanks at both ends (see
	// test_cmdline.cpp); before PR D of Phase 10 it read its first word.
	CHECK(readValue<Beagle::String>("two words").getWrappedValue() == "two words");
	CHECK(readValue<Beagle::Char>("x").getWrappedValue() == 'x');
}

TEST_CASE("Array elements are read as strictly as wrappers")
{
	CHECK(readValue<Beagle::UIntArray>("1,2,3").size() == 3);
	CHECK(readValue<Beagle::UIntArray>("20/20/20").size() == 3);
	CHECK(readValue<Beagle::UIntArray>(" 1, 2 ,3, ").size() == 3);
	CHECK(readValue<Beagle::UIntArray>("1 2").size() == 2);
	CHECK(readValue<Beagle::UIntArray>("").empty());
	const Beagle::DoubleArray lDoubles = readValue<Beagle::DoubleArray>("0.5,1e-3,-2");
	REQUIRE(lDoubles.size() == 3);
	CHECK(lDoubles[1] == 1e-3);
	CHECK(lDoubles[2] == -2.0);
	const Beagle::BoolArray lBools = readValue<Beagle::BoolArray>("true,0,1,false");
	REQUIRE(lBools.size() == 4);
	CHECK(lBools[0] == true);
	CHECK(lBools[3] == false);
	CHECK_THROWS_AS(readValue<Beagle::UIntArray>("1,-1"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::UIntArray>("1,,2"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::IntArray>("1e3"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::IntArray>("1,abc"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::IntArray>("1.5"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::BoolArray>("true,yes"), Beagle::IOException);
	CHECK(messageOf<Beagle::IntArray>("1,abc").find("'abc'") != std::string::npos);
}

TEST_CASE("A malformed register value names its key")
{
	Beagle::Register lRegister;
	lRegister.insertEntry("test.count", new Beagle::UInt(1), Beagle::Register::Description());
	std::istringstream    lStream("<?xml version=\"1.0\"?><Register><Entry key=\"test.count\">abc</Entry></Register>");
	Beagle::XML::Document lDocument(lStream);
	std::string           lMessage;
	try {
		lRegister.read(lDocument.getFirstDataTag());
	} catch(Beagle::IOException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("'test.count'") != std::string::npos);
	CHECK(lMessage.find("'abc'") != std::string::npos);
}

namespace
{

// Writes a wrapper and returns its text.
template <class W>
std::string writeValue(const W& inValue)
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	inValue.write(lStreamer, false);
	return lOSS.str();
}

} // namespace

TEST_CASE("UChar is written and read as a number from 0 to 255")
{
	// Ruling B2 of Phase 10 PR D: a UChar was written as the raw character of
	// its code (0 a NUL, 32 a blank that read back as 0, 200 invalid UTF-8).
	CHECK(writeValue(Beagle::UChar(0)) == "0");
	CHECK(writeValue(Beagle::UChar(32)) == "32");
	CHECK(writeValue(Beagle::UChar(65)) == "65");
	CHECK(writeValue(Beagle::UChar(255)) == "255");
	for(unsigned int lCode = 0; lCode < 256; ++lCode) {
		CAPTURE(lCode);
		const Beagle::UChar lValue(static_cast<unsigned char>(lCode));
		CHECK(readValue<Beagle::UChar>(writeValue(lValue)).getWrappedValue() == lCode);
	}
	CHECK(readValue<Beagle::UChar>(" 7 ").getWrappedValue() == 7);
	CHECK_THROWS_AS(readValue<Beagle::UChar>("256"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::UChar>("-1"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::UChar>("12x"), Beagle::IOException);
	CHECK_THROWS_AS(readValue<Beagle::UChar>("ab"), Beagle::IOException);
	CHECK(messageOf<Beagle::UChar>("300").find("UChar") != std::string::npos);
}

TEST_CASE("UChar still reads a single non-digit character, as written before 4.0")
{
	CHECK(readValue<Beagle::UChar>("A").getWrappedValue() == 65);
	CHECK(readValue<Beagle::UChar>(" z ").getWrappedValue() == 122);
	// A single digit is a number now: "7" reads 7, not 55.
	CHECK(readValue<Beagle::UChar>("7").getWrappedValue() == 7);
}
