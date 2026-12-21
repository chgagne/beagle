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

// 4.1.0 (wave 6, s8a): text output without streams. int2str/uint2str use
// std::to_chars and dbl2str snprintf("%.*g"); BitString reads and writes its
// bits without per-bit stream operations; Document::parse copies the text only
// when a tag name must be escaped; the Streamer writes opening tags and
// text-only elements directly. Each must give the bytes of the 4.0.0 route,
// which these tests compute next to the new one.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/Core/XMLNames.hpp"

#include "pugixml.hpp"

#include <cfloat>
#include <climits>
#include <clocale>
#include <cmath>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace
{

// The 4.0.0 int2str/uint2str/dbl2str: a std::ostringstream.
template <class T>
std::string streamText(T inValue)
{
	std::ostringstream lOSS;
	lOSS << inValue;
	return lOSS.str();
}

std::string streamDouble(double inValue, unsigned int inPrecision)
{
	std::ostringstream lOSS;
	lOSS.precision(inPrecision);
	lOSS << inValue;
	return lOSS.str();
}

// Streamer text of a function writing on it.
template <class F>
std::string streamerText(F inWrite)
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	inWrite(lStreamer);
	lStreamer.closeAll();
	return lOSS.str();
}

// What pugixml 4.0.0's route printed for a node: format_raw.
std::string pugiRaw(const pugi::xml_node& inNode)
{
	std::ostringstream lOSS;
	inNode.print(lOSS, "", pugi::format_raw, pugi::encoding_utf8);
	return lOSS.str();
}

// Every byte from 1 to 31, the five XML specials and UTF-8 text.
std::string specialText()
{
	std::string lText;
	for(int c = 1; c < 32; ++c) lText += char(c);
	lText += "&<>\"' caf\xC3\xA9 end";
	return lText;
}

}

TEST_CASE("int2str and uint2str give the text of std::ostream")
{
	const long lSigned[] = {0, 1, -1, 9, 10, -10, 1234567, -7654321, LONG_MAX, LONG_MIN, LONG_MAX - 1, LONG_MIN + 1};
	for(long lValue : lSigned) CHECK(Beagle::int2str(lValue) == streamText(lValue));
	const unsigned long lUnsigned[] = {0UL, 1UL, 9UL, 10UL, 4294967295UL, 4294967296UL, ULONG_MAX, ULONG_MAX - 1};
	for(unsigned long lValue : lUnsigned) CHECK(Beagle::uint2str(lValue) == streamText(lValue));
	std::mt19937_64 lEngine(7);
	for(int i = 0; i < 10000; ++i) {
		const unsigned long lBits = (unsigned long)lEngine();
		const long          lValue = (long)(lBits >> (lBits % 64));
		REQUIRE(Beagle::int2str(lValue) == streamText(lValue));
		REQUIRE(Beagle::int2str(-lValue) == streamText(-lValue));
		REQUIRE(Beagle::uint2str(lBits >> (lBits % 61)) == streamText(lBits >> (lBits % 61)));
	}
}

TEST_CASE("dbl2str gives the text of std::ostream for every precision")
{
	std::vector<double>                    lValues = {0.,
	                                                  -0.,
	                                                  1.,
	                                                  -1.,
	                                                  0.5,
	                                                  0.1,
	                                                  1. / 3.,
	                                                  5050.,
	                                                  2.5,
	                                                  0.15,
	                                                  1e-5,
	                                                  1e-4,
	                                                  123456789012345678.,
	                                                  1e21,
	                                                  1e22,
	                                                  -1e-300,
	                                                  DBL_MAX,
	                                                  -DBL_MAX,
	                                                  DBL_MIN,
	                                                  std::numeric_limits<double>::denorm_min(),
	                                                  9.999999999999999e22,
	                                                  0.30000000000000004};
	std::mt19937_64                        lEngine(11);
	std::uniform_real_distribution<double> lUnit(-1., 1.);
	std::uniform_int_distribution<int>     lExponent(-320, 308);
	for(int i = 0; i < 3000; ++i) lValues.push_back(std::ldexp(lUnit(lEngine), lExponent(lEngine)));
	const unsigned int lPrecisions[] = {0, 1, 2, 3, 6, 9, 12, 15, 16, 17, 20, 30};
	for(double lValue : lValues) {
		for(unsigned int lPrecision : lPrecisions) {
			INFO(lValue << " at precision " << lPrecision);
			REQUIRE(Beagle::dbl2str(lValue, lPrecision) == streamDouble(lValue, lPrecision));
		}
		REQUIRE(Beagle::dbl2str(lValue) == streamDouble(lValue, 12));
	}
	// Exact ties keep the text of the C library (macOS: "5.0e+03"), as the stream does.
	CHECK(Beagle::dbl2str(5050., 2) == streamDouble(5050., 2));
	CHECK(Beagle::dbl2str(std::nan("")) == "nan");
	CHECK(Beagle::dbl2str(HUGE_VAL) == "inf");
	CHECK(Beagle::dbl2str(-HUGE_VAL) == "-inf");
	// A text longer than the buffer goes through the stream.
	CHECK(Beagle::dbl2str(DBL_MAX, 600) == streamDouble(DBL_MAX, 600));
}

TEST_CASE("dbl2str writes a decimal point under a C locale whose decimal separator is a comma")
{
	const char* const lNames[] = {"fr_FR.UTF-8", "fr_FR.utf8", "de_DE.UTF-8", "de_DE.utf8", "fr_CA.UTF-8"};
	const std::string lSaved = std::setlocale(LC_NUMERIC, nullptr);
	bool              lFound = false;
	for(const char* lName : lNames) {
		if(std::setlocale(LC_NUMERIC, lName) == nullptr) continue;
		char lProbe[16];
		std::snprintf(lProbe, sizeof(lProbe), "%.1f", 0.5);
		if(std::string(lProbe) != "0,5") continue;
		lFound = true;
		break;
	}
	std::string lText, lStream;
	if(lFound) {
		lText = Beagle::dbl2str(0.5);
		lStream = streamDouble(0.5, 12);
	}
	std::setlocale(LC_NUMERIC, lSaved.c_str());
	if(!lFound) {
		MESSAGE("no locale with a comma decimal separator installed: case skipped");
		return;
	}
	CHECK(lText == "0.5");
	CHECK(lText == lStream);
}

TEST_CASE("BitString reads its bits as std::istream >> char did and writes them back")
{
	auto lRead = [](const std::string& inText) {
		std::istringstream        lIn("<Genotype type=\"BitStr-BitString\">" + inText + "</Genotype>");
		Beagle::XML::Document     lDocument(lIn);
		Beagle::Context           lContext;  // not used by BitString::readWithContext
		Beagle::BitStr::BitString lBits;
		lBits.readWithContext(lDocument.getFirstDataTag(), lContext);
		std::string lOut;
		for(unsigned int i = 0; i < lBits.size(); ++i) lOut += lBits[i] ? '1' : '0';
		return lOut;
	};
	CHECK(lRead("0110") == "0110");
	CHECK(lRead(" 01\t1\n0\r\n 1 ") == "01101");
	CHECK_THROWS_AS(lRead("01x1"), Beagle::IOException);
	CHECK_THROWS_AS(lRead("012"), Beagle::IOException);

	Beagle::BitStr::BitString lBits;
	for(int i = 0; i < 70; ++i) lBits.push_back((i % 3) == 1);
	const std::string lText = lBits.serialize();
	std::string       lExpected;
	for(int i = 0; i < 70; ++i) lExpected += ((i % 3) == 1) ? '1' : '0';
	CHECK(lText.find(">" + lExpected + "<") != std::string::npos);
	CHECK(lText.find("size=\"70\"") != std::string::npos);
}

TEST_CASE("hasInvalidTagName is true exactly when encodeInvalidTagNames changes the text")
{
	const std::string lTexts[] = {
		"",
		"plain text",
		"<a>1</a>",
		"<a b=\"<0/>\"><c/></a>",
		"<G><NOT><0/></NOT><1/></G>",
		"<G><-2.5 v=\"1\"/></G>",
		"<!-- <0/> --><a/>",
		"<![CDATA[<0/>]]><a/>",
		"<?pi <0/>?><a/>",
		"<!DOCTYPE a [<!ELEMENT a ANY>]><a/>",
		"<a></0>",
		"<a x='<1>'>t</a><.b/>",
		"<",
		"<a",
		"<a b=\"unterminated",
		"< a/>",
		"<\xC3\xA9t\xC3\xA9/>",
		"<_x0030_/>",
		"<a\tb=\"1\"/><b\n/><c\r/>"};
	for(const std::string& lText : lTexts) {
		INFO(lText);
		CHECK(Beagle::XML::detail::hasInvalidTagName(lText) ==
		      (Beagle::XML::detail::encodeInvalidTagNames(lText) != lText));
	}
	CHECK(Beagle::XML::detail::encodeInvalidTagNames("<G><0/></G>") == "<G><_x0030_/></G>");
	CHECK(Beagle::XML::detail::hasInvalidTagName("<G><0/></G>"));
	CHECK_FALSE(Beagle::XML::detail::hasInvalidTagName("<G><a/></G>"));
}

TEST_CASE("Beagle::XML::Document::parse reads a text larger than its read block")
{
	std::string lXML = "<Root>";
	for(int i = 0; i < 5000; ++i) lXML += "<E i=\"" + std::to_string(i) + "\">" + std::to_string(i * 7) + "</E>";
	lXML += "<0/></Root>";
	std::istringstream    lIn(lXML);
	Beagle::XML::Document lDocument(lIn);
	REQUIRE(lDocument.getFirstDataTag());
	CHECK(lDocument.getFirstDataTag()->getChildCount() == 5001);
	Beagle::XML::ConstIterator lChild = lDocument.getFirstDataTag()->getFirstChild();
	for(int i = 0; i < 4999; ++i) ++lChild;
	CHECK(lChild->getAttribute("i") == "4999");
	++lChild;
	CHECK(lChild->getValue() == "0");
}

TEST_CASE("Beagle::XML::Streamer writes opening tags and text-only elements with pugixml's bytes")
{
	const std::string lSpecial = specialText();
	const std::string lText = streamerText([&](Beagle::XML::Streamer& ioStreamer) {
		ioStreamer.openTag("Root");
		ioStreamer.insertAttribute("a", lSpecial);
		ioStreamer.insertAttribute("b", "");
		ioStreamer.openTag("Leaf", false);
		ioStreamer.insertAttribute("c", lSpecial);
		ioStreamer.insertStringContent(lSpecial);
		ioStreamer.closeTag();
		ioStreamer.openTag("Empty", false);
		ioStreamer.closeTag();
		ioStreamer.openTag("EmptyText", false);
		ioStreamer.insertStringContent("");
		ioStreamer.closeTag();
		ioStreamer.openTag("Two", false);
		ioStreamer.insertStringContent("x>y", false);
		ioStreamer.insertStringContent("&z", true);
		ioStreamer.closeTag();
		ioStreamer.closeTag();
	});

	// The same tree printed by pugixml, as 4.0.0 printed it.
	pugi::xml_document lDoc;
	pugi::xml_node     lRoot = lDoc.append_child("Root");
	lRoot.append_attribute("a").set_value(lSpecial.c_str());
	lRoot.append_attribute("b").set_value("");
	pugi::xml_node lLeaf = lRoot.append_child("Leaf");
	lLeaf.append_attribute("c").set_value(lSpecial.c_str());
	lLeaf.append_child(pugi::node_pcdata).set_value(lSpecial.c_str());
	lRoot.append_child("Empty");
	// insertStringContent("") adds no text node: EmptyText has no child, as
	// Empty. (An element with one empty text node, which the streamer never
	// builds, prints <x/> with pugixml 1.16 and <x></x> before it; the direct
	// writer leaves that case to the linked pugixml.)
	lRoot.append_child("EmptyText");
	pugi::xml_node lTwo = lRoot.append_child("Two");
	lTwo.append_child(pugi::node_pcdata).set_value("x>y");
	lTwo.append_child(pugi::node_pcdata).set_value("&z");

	pugi::xml_document lOpenCopy;
	pugi::xml_node     lOpen = lOpenCopy.append_child("Root");
	for(pugi::xml_attribute lAttr = lRoot.first_attribute(); lAttr; lAttr = lAttr.next_attribute())
		lOpen.append_attribute(lAttr.name()).set_value(lAttr.value());
	std::ostringstream lOpenText;
	lOpen.print(lOpenText, "", pugi::format_raw | pugi::format_no_empty_element_tags, pugi::encoding_utf8);
	std::string lOpenTag = lOpenText.str();
	lOpenTag.erase(lOpenTag.size() - std::string("</Root>").size());

	const std::string lExpected = lOpenTag + "\n" +
		"  " + pugiRaw(lLeaf) + "\n" +
		"  " + pugiRaw(lRoot.child("Empty")) + "\n" +
		"  " + pugiRaw(lRoot.child("EmptyText")) + "\n" +
		"  " + pugiRaw(lTwo) + "\n" +
		"</Root>\n";
	CHECK(lText == lExpected);
	CHECK(lText.find("&#09;") != std::string::npos);
	CHECK(lText.find("<Empty/>") != std::string::npos);
}
