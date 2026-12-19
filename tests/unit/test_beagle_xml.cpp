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

// Beagle::XML, the XML layer built on pugixml (Open BEAGLE 4.0, Phase 5).
// Reading: the trees it builds equal the ones PACC::XML built from the same
// text. PACC XML is gone; its trees were recorded as canonical dumps under
// tests/data/xml-expected/ (see "Canonical tree dumps" below) before it was
// deleted. Files written by devel's PACC Streamer are included (ISO-8859-1,
// element names such as <0/>).
// Writing: values round-trip, output is streamed element by element, and element
// names that are not XML names are escaped reversibly (decision X5).

#include "doctest.h"

#include "Beagle/config.hpp"
#include "Beagle/Core/XML.hpp"
#include "Beagle/Core/XMLNames.hpp"

#include "pugixml.hpp"

#ifdef BEAGLE_HAVE_LIBZ
#include "gzstream.h"
#endif

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{

// --- Canonical tree dumps, recorded with PACC and compared with Beagle::XML --
//
// tests/data/xml-expected/ holds the dump PACC::XML produced for each input.

// One line per node (type number and quoted value, indented by depth), followed
// by one line per attribute sorted by name (PACC keeps attributes in a map, so
// document order was never part of its trees). Bytes outside printable ASCII
// are written as \xNN.
std::string quoted(const std::string& inText)
{
	std::string lOut = "\"";
	for(unsigned char lChar : inText) {
		if(lChar == '\\')
			lOut += "\\\\";
		else if(lChar == '"')
			lOut += "\\\"";
		else if(lChar == '\n')
			lOut += "\\n";
		else if(lChar == '\r')
			lOut += "\\r";
		else if(lChar == '\t')
			lOut += "\\t";
		else if(lChar < 0x20 || lChar >= 0x7F) {
			static const char* const lHex = "0123456789abcdef";
			lOut += "\\x";
			lOut += lHex[lChar >> 4];
			lOut += lHex[lChar & 15];
		} else
			lOut += char(lChar);
	}
	return lOut + "\"";
}

std::map<std::string, std::string> attributesOf(const Beagle::XML::Node& inNode)
{
	return std::map<std::string, std::string>(inNode.getAttributes().begin(), inNode.getAttributes().end());
}

Beagle::XML::ConstIterator childrenOf(const Beagle::XML::Node& inNode)
{
	return Beagle::XML::ConstIterator(inNode.getFirstChild());
}

template <class Iterator>
void dumpSiblings(Iterator inFirst, unsigned int inDepth, std::ostream& ioOut)
{
	for(Iterator lNode = inFirst; lNode; ++lNode) {
		ioOut << std::string(2 * inDepth, ' ') << int(lNode->getType()) << ' ' << quoted(lNode->getValue()) << '\n';
		for(const auto& lAttribute : attributesOf(*lNode)) {
			ioOut << std::string(2 * inDepth + 2, ' ') << '@' << quoted(lAttribute.first) << '=' << quoted(lAttribute.second) << '\n';
		}
		dumpSiblings(childrenOf(*lNode), inDepth + 1, ioOut);
	}
}

std::string dumpBeagle(std::istream& ioStream, const std::string& inName)
{
	Beagle::XML::Document lDocument(ioStream, inName);
	std::ostringstream    lOSS;
	dumpSiblings(lDocument.getFirstRoot(), 0, lOSS);
	return lOSS.str();
}

std::string dumpBeagle(const std::string& inText)
{
	std::istringstream lISS(inText);
	return dumpBeagle(lISS, "beagle");
}

const std::string kExpectedDir = std::string(BEAGLE_TEST_DATA_DIR) + "/xml-expected/";

// Contents of an expected-tree file ("" and a failed check when it is missing).
// A name ending in .gz is read through gzstream.
std::string readExpected(const std::string& inName)
{
	const std::string  lPath = kExpectedDir + inName;
	std::ostringstream lOSS;
	if(inName.size() > 3 && inName.compare(inName.size() - 3, 3, ".gz") == 0) {
#ifdef BEAGLE_HAVE_LIBZ
		igzstream lStream(lPath.c_str());
		lOSS << lStream.rdbuf();
#endif
	} else {
		std::ifstream lStream(lPath.c_str(), std::ios::binary);
		lOSS << lStream.rdbuf();
	}
	return lOSS.str();
}

// The dump of what Beagle::XML builds from inText equals the recorded file.
void checkParse(const std::string& inName, const std::string& inText)
{
	const std::string lExpected = readExpected(inName);
	CAPTURE(inName);
	CHECK(!lExpected.empty());
	CHECK(dumpBeagle(inText) == lExpected);
}

Beagle::XML::ConstIterator parseFirstDataTag(Beagle::XML::Document& ioDocument, const std::string& inText)
{
	std::istringstream lISS(inText);
	ioDocument.parse(lISS, "test");
	return ioDocument.getFirstDataTag();
}

std::vector<std::string> childNames(Beagle::XML::ConstIterator inParent)
{
	std::vector<std::string> lNames;
	for(Beagle::XML::ConstIterator lChild = inParent->getFirstChild(); lChild; ++lChild) {
		lNames.push_back(lChild->getValue());
	}
	return lNames;
}

// Text of the document being parsed in the tests below.
const char* const kDocument =
	"<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?>\n"
	"<!-- top comment -->\n"
	"<Beagle version=\"4.0\" generation=\"3\">\n"
	"  <Register>\n"
	"    <Entry key=\"a.b\">  12  </Entry>\n"
	"    <Entry key=\"c\" extra='q'>x &amp; y &lt; z</Entry>\n"
	"  </Register>\n"
	"  <!--inner-->\n"
	"  <Data><![CDATA[raw <stuff> & co]]></Data>\n"
	"  <Mixed>before<Child/>after</Mixed>\n"
	"  <Empty/>\n"
	"</Beagle>\n";

} // namespace


TEST_CASE("Beagle::XML::Document reads elements, attributes, text, comments and CDATA as PACC did")
{
	Beagle::XML::Document lDocument;
	std::istringstream    lISS(kDocument);
	lDocument.parse(lISS, "doc.xml");

	Beagle::XML::ConstIterator lFirst = lDocument.getFirstRoot();
	REQUIRE(lFirst);
	CHECK(lFirst->getType() == Beagle::XML::eDecl);
	CHECK(lFirst->getValue() == "xml");
	CHECK(lFirst->getAttribute("encoding") == "ISO-8859-1");
	++lFirst;
	REQUIRE(lFirst);
	CHECK(lFirst->getType() == Beagle::XML::eComment);
	CHECK(lFirst->getValue() == " top comment ");

	Beagle::XML::ConstIterator lRoot = lDocument.getFirstDataTag();
	REQUIRE(lRoot);
	CHECK(lRoot->getType() == Beagle::XML::eData);
	CHECK(lRoot->getValue() == "Beagle");
	CHECK(lRoot->getAttribute("version") == "4.0");
	CHECK(lRoot->isDefined("generation"));
	// An absent attribute reads as the empty string, as in PACC.
	CHECK(lRoot->getAttribute("missing") == "");
	CHECK(!lRoot->isDefined("missing"));
	CHECK(lRoot->getChildCount() == 5);
	CHECK(childNames(lRoot) == std::vector<std::string>({"Register", "inner", "Data", "Mixed", "Empty"}));

	Beagle::XML::ConstIterator lRegister = lRoot->getFirstChild();
	Beagle::XML::ConstIterator lEntry = lRegister->getFirstChild();
	REQUIRE(lEntry);
	CHECK(lEntry->getAttribute("key") == "a.b");
	// Text is trimmed, as PACC did.
	REQUIRE(lEntry->getFirstChild());
	CHECK(lEntry->getFirstChild()->getType() == Beagle::XML::eString);
	CHECK(lEntry->getFirstChild()->getValue() == "12");
	lEntry = lEntry->getNextSibling();
	REQUIRE(lEntry);
	CHECK(lEntry->getAttribute("extra") == "q");
	CHECK(lEntry->getFirstChild()->getValue() == "x & y < z");
	CHECK(!lEntry->getNextSibling());

	Beagle::XML::ConstIterator lChild = lRegister;
	++lChild;
	CHECK(lChild->getType() == Beagle::XML::eComment);
	++lChild;
	REQUIRE(lChild->getFirstChild());
	CHECK(lChild->getFirstChild()->getType() == Beagle::XML::eCDATA);
	CHECK(lChild->getFirstChild()->getValue() == "raw <stuff> & co");
	++lChild;
	CHECK(childNames(lChild) == std::vector<std::string>({"before", "Child", "after"}));
	CHECK(lChild->getFirstChild()->getType() == Beagle::XML::eString);
	++lChild;
	CHECK(lChild->getValue() == "Empty");
	CHECK(!lChild->getFirstChild());
	CHECK(lChild->getChildCount() == 0);
	++lChild;
	CHECK(!lChild);

	// Iterators: postfix, decrement, comparison, parent.
	Beagle::XML::ConstIterator lA = lRoot->getFirstChild();
	Beagle::XML::ConstIterator lB = lA++;
	CHECK(lB == lRoot->getFirstChild());
	CHECK(lA != lB);
	--lA;
	CHECK(lA == lB);
	CHECK(lA->getParent() == &(*lRoot));

	// The same tree as PACC's.
	checkParse("document.txt", kDocument);
}

TEST_CASE("Beagle::XML::Node built on its own wraps a value, as Evolver does for -OB arguments")
{
	Beagle::XML::Node          lNode("0.25", Beagle::XML::eString);
	Beagle::XML::ConstIterator lIter(&lNode);
	REQUIRE(lIter);
	CHECK(lIter->getType() == Beagle::XML::eString);
	CHECK(lIter->getValue() == "0.25");
	CHECK(!lIter->getFirstChild());
	CHECK(!Beagle::XML::ConstIterator());
	const Beagle::XML::Node lCopy(lNode);
	CHECK(lCopy.getValue() == "0.25");
}

TEST_CASE("Beagle::XML::ConstFinder finds the paths Beagle uses as PACC::XML::ConstFinder did")
{
	const std::string lText =
		"<Beagle><System><Register><Entry key=\"a\"/></Register></System>"
		"<Evolver><Register/></Evolver><Vivarium><Population><Deme><Individual/>"
		"<Individual/></Deme></Population></Vivarium></Beagle>";
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lText);
	std::ostringstream         lRecord;

	const char* const lPaths[] = {"/Beagle", "/Beagle/Evolver", "/Beagle/System", "/Beagle/Vivarium",
	                              "/Beagle//Register", "Beagle//Register", "//Individual", "Register",
	                              "System", "/Beagle/*", "//Entry/..", "/Other", "//*"};
	for(const char* lPath : lPaths) {
		CAPTURE(lPath);
		Beagle::XML::ConstFinder   lFinder(lRoot);
		Beagle::XML::ConstIterator lFound = lFinder.find(lPath);
		unsigned int               lCount = 0;
		lRecord << lPath << '\n';
		while(lFound) {
			lRecord << "  " << lFound->getValue() << ' ' << lFound->getChildCount() << '\n';
			lFound = lFinder.findNext();
			++lCount;
		}
		if(std::string(lPath) == "/Beagle//Register") CHECK(lCount == 2);
		if(std::string(lPath) == "//Individual") CHECK(lCount == 2);
		if(std::string(lPath) == "/Other") CHECK(lCount == 0);
	}
	// The paths and what PACC::XML::ConstFinder found for each, recorded.
	CHECK(lRecord.str() == readExpected("finder.txt"));
}

TEST_CASE("Beagle::XML::Streamer writes special characters that read back unchanged (Review Focus 1)")
{
	const std::string     lAttribute = "  <tag> & \"double\" 'single' caf\xC3\xA9 \xE9 tab\there  ";
	const std::string     lText = "a < b && c > d \"q\" 'r' caf\xC3\xA9 \xE9";
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	lStreamer.insertHeader();
	lStreamer.openTag("Root");
	lStreamer.insertAttribute("value", lAttribute);
	lStreamer.insertAttribute("cstr", "x<y");
	lStreamer.openTag("Text", false);
	lStreamer.insertStringContent(lText);
	lStreamer.closeTag();
	lStreamer.openTag("Raw", false);
	lStreamer.insertStringContent("1.5;-0.25;2", false);
	lStreamer.closeTag();
	lStreamer.closeTag();

	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lOSS.str());
	REQUIRE(lRoot);
	CHECK(lRoot->getAttribute("value") == lAttribute);
	CHECK(lRoot->getAttribute("cstr") == "x<y");
	Beagle::XML::ConstIterator lChild = lRoot->getFirstChild();
	REQUIRE(lChild);
	CHECK(lChild->getFirstChild()->getValue() == lText);
	++lChild;
	CHECK(lChild->getFirstChild()->getValue() == "1.5;-0.25;2");
	// pugixml writes the tab as &#09;, which PACC did not decode: no comparison with PACC here.
	CHECK(lOSS.str().find("&#09;") != std::string::npos);
}

TEST_CASE("Beagle::XML::Streamer formats numbers through the stream precision, as PACC's Streamer did")
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	CHECK(lStreamer.getPrecision() == 6);  // the stream default, as for PACC's Streamer
	for(int lPass = 0; lPass < 2; ++lPass) {
		if(lPass == 1) {
			lStreamer.setPrecision(12);
			CHECK(lStreamer.getPrecision() == 12);
		}
		lStreamer.openTag("V");
		lStreamer.insertAttribute("d", 0.1234567890123456);
		lStreamer.insertAttribute("f", 3.25f);
		lStreamer.insertAttribute("big", 1.0e300);
		lStreamer.insertAttribute("i", -42);
		lStreamer.insertAttribute("u", 4000000000u);
		lStreamer.insertAttribute("b", true);
		lStreamer.insertAttribute("c", 'x');
		lStreamer.closeTag();
	}
	// The same text read by both layers, and each streamer's own text.
	checkParse("streamer-numbers-beagle-text.txt", lOSS.str());
	checkParse("streamer-numbers.txt", lOSS.str());  // PACC's Streamer wrote the same tree
	std::istringstream    lStream(lOSS.str());
	Beagle::XML::Document lDocument(lStream);
	CHECK(lDocument.getFirstDataTag()->getAttribute("d") == "0.123457");
}

TEST_CASE("Beagle::XML::Streamer declares UTF-8 only")
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	CHECK_THROWS_AS(lStreamer.insertHeader("ISO-8859-1"), std::invalid_argument);
	CHECK(lOSS.str().empty());
	lStreamer.insertHeader("UTF-8");
	CHECK(lOSS.str() == "<?xml version=\"1.0\"?>\n");
}

TEST_CASE("Beagle::XML::Streamer writes the tree PACC's Streamer wrote for the same calls")
{
	// Indented elements, a one-line child holding nested elements, text between
	// child elements, unconverted plain text, a comment and numeric attributes.
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	auto                  lWrite = [](auto& ioStreamer) {
		ioStreamer.openTag("Population");
		ioStreamer.insertAttribute("size", 2);
		for(int i = 0; i < 2; ++i) {
			ioStreamer.openTag("Individual");
			ioStreamer.insertAttribute("size", 1);
			ioStreamer.openTag("Genotype", false);
			ioStreamer.insertAttribute("type", "GP-Tree");
			ioStreamer.openTag("Add");
			ioStreamer.openTag("X");
			ioStreamer.closeTag();
			ioStreamer.openTag("Mul");
			ioStreamer.openTag("Y");
			ioStreamer.closeTag();
			ioStreamer.openTag("E");
			ioStreamer.insertAttribute("value", 0.1234567890123);
			ioStreamer.closeTag();
			ioStreamer.closeTag();
			ioStreamer.closeTag();
			ioStreamer.closeTag();
			ioStreamer.insertStringContent("text between children");
			ioStreamer.openTag("Fitness", false);
			ioStreamer.insertAttribute("type", "SimpleFitness");
			ioStreamer.insertStringContent("0.5", false);
			ioStreamer.closeTag();
			ioStreamer.insertStringContent("plain unconverted text", false);
			ioStreamer.insertComment("after fitness");
			ioStreamer.closeTag();
		}
		ioStreamer.closeTag();
	};
	lWrite(lStreamer);
	checkParse("streamer-parity.txt", lOSS.str());  // PACC's Streamer wrote the same tree
	std::istringstream    lStream(lOSS.str());
	Beagle::XML::Document lDocument(lStream);
	REQUIRE(lDocument.getFirstDataTag());
	CHECK(lDocument.getFirstDataTag()->getChildCount() == 2);
}

TEST_CASE("Beagle::XML::Streamer writes each element when it closes (Review Focus 2)")
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	lStreamer.insertHeader();
	lStreamer.openTag("Beagle");
	lStreamer.insertAttribute("version", "4.0.0");
	lStreamer.openTag("Logger");
	CHECK(lOSS.str() == "<?xml version=\"1.0\"?>\n");

	const char* const lClosers = "</Logger></Beagle>";
	lStreamer.openTag("Log", false);
	lStreamer.insertAttribute("level", "2");
	lStreamer.insertStringContent("first message", false);
	lStreamer.closeTag();
	{
		// The entry is out, after the opening tags of its still-open ancestors.
		const std::string lSoFar = lOSS.str();
		CHECK(lSoFar.find("<Log level=\"2\">first message</Log>") != std::string::npos);
		Beagle::XML::Document      lDocument;
		Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lSoFar + lClosers);
		REQUIRE(lRoot);
		CHECK(lRoot->getAttribute("version") == "4.0.0");
		REQUIRE(lRoot->getFirstChild());
		CHECK(lRoot->getFirstChild()->getChildCount() == 1);
	}

	lStreamer.openTag("Log");
	lStreamer.openTag("Individual");
	lStreamer.insertAttribute("size", 1);
	lStreamer.openTag("Fitness", false);
	lStreamer.insertStringContent("0.5", false);
	lStreamer.closeTag();
	// The child is written before its parent closes.
	CHECK(lOSS.str().find("<Fitness>0.5</Fitness>") != std::string::npos);
	lStreamer.closeTag();
	lStreamer.insertComment("between");
	lStreamer.closeTag();
	{
		Beagle::XML::Document      lDocument;
		Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lOSS.str() + lClosers);
		REQUIRE(lRoot);
		CHECK(lRoot->getFirstChild()->getChildCount() == 2);
	}
	lStreamer.closeAll();

	CHECK(lOSS.str() ==
	      "<?xml version=\"1.0\"?>\n"
	      "<Beagle version=\"4.0.0\">\n"
	      "  <Logger>\n"
	      "    <Log level=\"2\">first message</Log>\n"
	      "    <Log>\n"
	      "      <Individual size=\"1\">\n"
	      "        <Fitness>0.5</Fitness>\n"
	      "      </Individual>\n"
	      "      <!--between-->\n"
	      "    </Log>\n"
	      "  </Logger>\n"
	      "</Beagle>\n");
}

TEST_CASE("Beagle::XML::Streamer with an indentation width of 0 writes one line, as Object::serialize needs")
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS, 0);
	lStreamer.openTag("Genotype");
	lStreamer.insertAttribute("size", 2);
	lStreamer.openTag("Add");
	lStreamer.openTag("X");
	lStreamer.closeTag();
	lStreamer.openTag("Y");
	lStreamer.closeTag();
	lStreamer.closeTag();
	lStreamer.closeTag();
	CHECK(lOSS.str().find('\n') == std::string::npos);
	checkParse("streamer-oneline.txt", lOSS.str());

	// Top-level content without any element is written as given (the value of a
	// parameter, for instance).
	std::ostringstream    lValue;
	Beagle::XML::Streamer lValueStreamer(lValue, 0);
	lValueStreamer.insertStringContent("0.125", false);
	CHECK(lValue.str() == "0.125");
}

TEST_CASE("Beagle::XML::Streamer inserts unconverted content as markup when it is well-formed, else as text")
{
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	lStreamer.openTag("Log", false);
	lStreamer.insertStringContent("tree: <Genotype size=\"1\"><X/></Genotype> done", false);
	lStreamer.closeTag();
	lStreamer.openTag("Log", false);
	lStreamer.insertStringContent("1 < 2 & 3", false);
	lStreamer.closeTag();

	const std::string          lText = "<R>" + lOSS.str() + "</R>";
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lText);
	REQUIRE(lRoot);
	Beagle::XML::ConstIterator lLog = lRoot->getFirstChild();
	CHECK(childNames(lLog) == std::vector<std::string>({"tree:", "Genotype", "done"}));
	++lLog;
	REQUIRE(lLog);
	CHECK(lLog->getFirstChild()->getValue() == "1 < 2 & 3");
}

TEST_CASE("Beagle::XML::Document reports malformed input with the file name and line (Review Focus 5)")
{
	Beagle::XML::Document lDocument;
	std::istringstream    lMismatch("<Beagle>\n  <Register>\n</Beagle>\n");
	try {
		lDocument.parse(lMismatch, "bad.conf");
		FAIL("no exception");
	} catch(std::runtime_error& inError) {
		const std::string lMessage = inError.what();
		CAPTURE(lMessage);
		CHECK(lMessage.find("bad.conf") != std::string::npos);
		CHECK(lMessage.find("line 3") != std::string::npos);
	}
	std::istringstream lTruncated("<?xml version=\"1.0\"?>\n<Beagle>\n  <Register>\n    <Entry key=\"x\">1</Entry>\n");
	try {
		lDocument.parse(lTruncated, "truncated.conf");
		FAIL("no exception");
	} catch(std::runtime_error& inError) {
		const std::string lMessage = inError.what();
		CAPTURE(lMessage);
		CHECK(lMessage.find("truncated.conf") != std::string::npos);
		CHECK(lMessage.find("line ") != std::string::npos);
	}
	CHECK_THROWS_AS(lDocument.parse(std::string("/nonexistent/beagle-xml-test.conf")), std::runtime_error);
	// An empty stream is an empty document, as with PACC.
	std::istringstream lEmpty("");
	lDocument.parse(lEmpty, "empty.conf");
	CHECK(!lDocument.getFirstDataTag());
}

TEST_CASE("Beagle::XML::Document reads an ISO-8859-1 file written by devel's PACC Streamer")
{
	// Exactly what PACC's Streamer wrote for insertHeader, openTag("Beagle"), the
	// attribute name="caf\xE9", a one-line Text holding "\xE9t\xE9 & hiver", closeAll.
	const std::string lText =
		"<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?>\n"
		"<Beagle name=\"caf\xE9\">\n"
		"    <Text>\xE9t\xE9 &amp; hiver</Text>\n"
		"</Beagle>\n";
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lText);
	REQUIRE(lRoot);
	// Decoded to UTF-8.
	CHECK(lRoot->getAttribute("name") == "caf\xC3\xA9");
	CHECK(lRoot->getFirstChild()->getFirstChild()->getValue() == "\xC3\xA9t\xC3\xA9 & hiver");
}

TEST_CASE("Element names that are not XML names are escaped reversibly (decision X5)")
{
	CHECK(Beagle::XML::detail::encodeName("Add") == "Add");
	CHECK(Beagle::XML::detail::encodeName("IN49") == "IN49");
	CHECK(Beagle::XML::detail::encodeName("a.b-c_d:e") == "a.b-c_d:e");
	CHECK(Beagle::XML::detail::encodeName("0") == "_x0030_");
	CHECK(Beagle::XML::detail::encodeName("1") == "_x0031_");
	CHECK(Beagle::XML::detail::encodeName("-2.5") == "_x002D_2.5");
	CHECK(Beagle::XML::detail::encodeName(".5") == "_x002E_5");
	CHECK(Beagle::XML::detail::encodeName("a b") == "a_x0020_b");
	CHECK(Beagle::XML::detail::encodeName("a+b") == "a_x002B_b");
	CHECK(Beagle::XML::detail::encodeName("_x0030_") == "_x005F_x0030_");
	CHECK(Beagle::XML::detail::encodeName("_x00") == "_x00");
	const char* const lNames[] = {"0", "1", "-2.5", ".5", "a b", "_x0030_", "a+b", "_x005F_", "Add", "x_x002Gy"};
	for(const char* lName : lNames) {
		CAPTURE(lName);
		CHECK(Beagle::XML::decodeName(Beagle::XML::detail::encodeName(lName)) == lName);
	}
	CHECK(Beagle::XML::decodeName("_x00E9_") == "\xC3\xA9");
	// A literal _xHHHH followed by an escaped character must not form a sequence.
	CHECK(Beagle::XML::detail::encodeName("_x0030 ") == "_x005F_x0030_x0020_");
	const char* const lTricky[] = {"_x0030 ", "_x0041+b", "_x0030", "a_x0041_", "_x0030_x0031_", "0_x0030 1"};
	for(const char* lName : lTricky) {
		CAPTURE(lName);
		CHECK(Beagle::XML::decodeName(Beagle::XML::detail::encodeName(lName)) == lName);
	}

	// Written by the Streamer: well-formed, and read back as the same names.
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	lStreamer.insertHeader();
	lStreamer.openTag("Genotype");
	for(const char* lName : lNames) {
		lStreamer.openTag(lName);
		lStreamer.closeTag();
	}
	lStreamer.closeTag();
	const std::string lWritten = lOSS.str();
	CHECK(lWritten.find("<_x0030_ />") != std::string::npos);
	CHECK(lWritten.find("<Add />") != std::string::npos);
	pugi::xml_document lPugi;
	CHECK(lPugi.load_string(lWritten.c_str()));

	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lWritten);
	REQUIRE(lRoot);
	std::vector<std::string> lExpected(std::begin(lNames), std::end(lNames));
	CHECK(childNames(lRoot) == lExpected);

#ifdef BEAGLE_TEST_PYTHON
	// The tree comparison tool (expat) reads it too: compare with the escaped names.
	const std::string lFile = "beagle_xml_escaped_names.xml";
	const std::string lExpectedFile = "beagle_xml_escaped_names_expected.xml";
	std::ofstream(lFile.c_str()) << lWritten;
	std::ofstream(lExpectedFile.c_str())
	    << "<Genotype><_x0030_/><_x0031_/><_x002D_2.5/><_x002E_5/><a_x0020_b/>"
	    << "<_x005F_x0030_/><a_x002B_b/><_x005F_x005F_/><Add/><x_x002Gy/></Genotype>";
	const std::string lCommand = std::string("\"") + BEAGLE_TEST_PYTHON + "\" \"" + BEAGLE_TEST_TOOLS_DIR + "/xml-tree-equal.py\" " + lFile + " " + lExpectedFile;
	CHECK(std::system(lCommand.c_str()) == 0);
	std::remove(lFile.c_str());
	std::remove(lExpectedFile.c_str());
#endif
}

TEST_CASE("Files from earlier versions with names such as <0/> read as PACC read them (decision X5)")
{
	const std::string lText =
		"<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?>\n"
		"<!-- <0/> stays in the comment -->\n"
		"<Genotype size=\"5\"><NOT><0/></NOT><1>t</1><-2.5 v=\"1\"/><.5/>"
		"<![CDATA[<0/>]]><?pi <0/>?><OR><0/><1/></OR></Genotype>\n";
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lText);
	REQUIRE(lRoot);
	CHECK(childNames(lRoot) == std::vector<std::string>({"NOT", "1", "-2.5", ".5", "<0/>", "pi <0/>", "OR"}));
	CHECK(lRoot->getFirstChild()->getFirstChild()->getValue() == "0");
	checkParse("legacy-names.txt", lText);
}

TEST_CASE("A '<' inside a quoted attribute value is not a tag (name escaping leaves values alone)")
{
	const char* const lInputs[] = {"<E v=\"a <-1 b\"/>", "<E v=\"x<5\"/>", "<E v='<0 and <1'/>",
	                               "<E v=\"a'<2\" w='b\"<3'/>"};
	const char* const lValues[] = {"a <-1 b", "x<5", "<0 and <1", "a'<2"};
	for(unsigned int i = 0; i < 4; ++i) {
		CAPTURE(lInputs[i]);
		// Plain pugixml accepts the text; Beagle::XML must read the same value.
		pugi::xml_document lPugi;
		REQUIRE(lPugi.load_string(lInputs[i]));
		CHECK(std::string(lPugi.first_child().attribute("v").value()) == lValues[i]);
		Beagle::XML::Document      lDocument;
		Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lInputs[i]);
		REQUIRE(lRoot);
		CHECK(lRoot->getAttribute("v") == lValues[i]);
	}
	// Both quote styles, and a name that does need escaping, in the same tag.
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, "<E v=\"a'<2\" w='b\"<3'><1 u=\"<0\"/></E>");
	REQUIRE(lRoot);
	CHECK(lRoot->getAttribute("w") == "b\"<3");
	CHECK(childNames(lRoot) == std::vector<std::string>({"1"}));
	CHECK(lRoot->getFirstChild()->getAttribute("u") == "<0");
}

TEST_CASE("An ISO-8859-1 declaration after leading white space is honoured")
{
	const std::string          lText = "\n \t<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?><a v=\"\xE9\"/>";
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseFirstDataTag(lDocument, lText);
	REQUIRE(lRoot);
	CHECK(lRoot->getAttribute("v") == "\xC3\xA9");
}

#ifdef BEAGLE_HAVE_LIBZ
TEST_CASE("Milestones written by devel read as the same trees as with PACC")
{
	// spambase-gen3 holds GP constants written as <0/> and <1/>. pacc-symbreg-gen5
	// is the symbreg continuation recorded with PACC; legacy_symbreg now compares
	// with symbreg-gen5, recorded by 4.0 since reading a GP tree no longer draws
	// random numbers (ruling 1b, gp-07).
	const char* const lFiles[] = {"onemax-gen3", "pacc-symbreg-gen5", "knapsack-nsga2-gen5",
	                              "maxfctfloat-cmaes-gen3", "ant-gen3", "spambase-gen3"};
	for(const char* lName : lFiles) {
		CAPTURE(lName);
		const std::string lPath = std::string(BEAGLE_TEST_DATA_DIR) + "/legacy/" + lName + ".obm.gz";
		const std::string lExpectedName = std::string("milestone-") + lName + ".txt.gz";
		const std::string lExpected = readExpected(lExpectedName);
		CHECK(!lExpected.empty());
		igzstream             lStream(lPath.c_str());
		Beagle::XML::Document lBeagle(lStream, lPath);
		REQUIRE(lBeagle.getFirstDataTag());
		CHECK(lBeagle.getFirstDataTag()->getValue() == "Beagle");
		std::ostringstream lDump;
		dumpSiblings(lBeagle.getFirstRoot(), 0, lDump);
		CHECK(lDump.str() == lExpected);
	}
}
#endif

TEST_CASE("Consecutive text contents of an indented element read back as PACC wrote them")
{
	// AntSimulator writes its trail one row at a time: PACC put each text content on
	// its own line, so the text read back holds the line breaks and indentation.
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	auto                  lWrite = [](auto& ioStreamer) {
		ioStreamer.openTag("System");
		ioStreamer.openTag("Trail");
		ioStreamer.insertAttribute("rows", 3);
		ioStreamer.insertStringContent("S@@.");
		ioStreamer.insertStringContent("..x.");
		ioStreamer.insertStringContent("....", false);
		ioStreamer.closeTag();
		ioStreamer.openTag("Mixed");
		ioStreamer.openTag("Child");
		ioStreamer.closeTag();
		ioStreamer.insertStringContent("first");
		ioStreamer.insertStringContent("second");
		ioStreamer.closeTag();
		ioStreamer.openTag("OneLine", false);
		ioStreamer.insertStringContent("a");
		ioStreamer.insertStringContent("b");
		ioStreamer.closeTag();
		ioStreamer.closeTag();
	};
	lWrite(lStreamer);
	checkParse("streamer-trail.txt", lOSS.str());  // PACC's Streamer wrote the same tree
	std::istringstream         lStream(lOSS.str());
	Beagle::XML::Document      lDocument(lStream);
	Beagle::XML::ConstIterator lTrail = lDocument.getFirstDataTag()->getFirstChild();
	REQUIRE(lTrail);
	CHECK(lTrail->getFirstChild()->getValue() == "S@@.\n    ..x.\n    ....");
}

TEST_CASE("Text outside any element parses as PACC parsed it")
{
	// GP::EphemeralT::read() parses a bare value such as "0.485843" and reads the root.
	checkParse("bare-text-1.txt", "0.485843");
	checkParse("bare-text-2.txt", "  1.5 \n");
	checkParse("bare-text-3.txt", "<?xml version=\"1.0\"?>\n<A/>tail<B>x</B>");
	std::istringstream    lISS("0.485843");
	Beagle::XML::Document lDocument(lISS);
	REQUIRE(lDocument.getFirstRoot());
	CHECK(lDocument.getFirstRoot()->getType() == Beagle::XML::eString);
	CHECK(lDocument.getFirstRoot()->getValue() == "0.485843");
}

TEST_CASE("Every shipped configuration file reads as the same tree as with PACC")
{
	// The .conf and .xml files of src/Beagle-Examples (the examples' configurations
	// and the ant trails).
	const std::filesystem::path lExamples =
		std::filesystem::path(BEAGLE_TEST_DATA_DIR) / ".." / ".." / "src" / "Beagle-Examples";
	REQUIRE(std::filesystem::is_directory(lExamples));
	unsigned int lCount = 0;
	for(const std::filesystem::directory_entry& lEntry : std::filesystem::recursive_directory_iterator(lExamples)) {
		const std::string lExtension = lEntry.path().extension().string();
		if(!lEntry.is_regular_file() || ((lExtension != ".conf") && (lExtension != ".xml"))) continue;
		const std::string lPath = lEntry.path().string();
		CAPTURE(lPath);
		std::string lExpectedName = "conf-" + std::filesystem::relative(lEntry.path(), lExamples).generic_string() + ".txt";
		for(char& lChar : lExpectedName)
			if(lChar == '/') lChar = '_';
		const std::string lExpected = readExpected(lExpectedName);
		CHECK(!lExpected.empty());
		std::ifstream lStream(lPath.c_str());
		CHECK(dumpBeagle(lStream, lPath) == lExpected);
		++lCount;
	}
	MESSAGE(lCount << " shipped files compared");
	CHECK(lCount > 30);
}

// 4.1.0 (W1, review row R1): Streamer::setAutoFlush(false) stops the flush after
// each closed element; the bytes written are the same.

namespace
{

// A stream buffer that holds text until the stream is flushed, and counts the flushes.
class FlushRecorderBuf : public std::streambuf
{
public:
	std::string mVisible;   // Text received before the last flush.
	std::string mPending;   // Text received since the last flush.
	unsigned    mSyncs = 0; // Number of flushes.

protected:
	int_type overflow(int_type inChar) override
	{
		if(!traits_type::eq_int_type(inChar, traits_type::eof())) mPending.push_back(traits_type::to_char_type(inChar));
		return traits_type::not_eof(inChar);
	}
	std::streamsize xsputn(const char* inData, std::streamsize inSize) override
	{
		mPending.append(inData, std::size_t(inSize));
		return inSize;
	}
	int sync() override
	{
		mVisible += mPending;
		mPending.clear();
		++mSyncs;
		return 0;
	}
};

// Writes a logger document holding a Stats-like object (indented elements, one-line leaves).
void writeStatsLikeDocument(Beagle::XML::Streamer& ioStreamer)
{
	ioStreamer.insertHeader();
	ioStreamer.openTag("Beagle");
	ioStreamer.insertAttribute("version", "4.1.0");
	ioStreamer.openTag("Logger");
	ioStreamer.openTag("Log", false);
	ioStreamer.insertStringContent("a <message> & text", true);
	ioStreamer.closeTag();
	ioStreamer.openTag("Log");
	ioStreamer.openTag("Stats");
	ioStreamer.insertAttribute("id", "deme0");
	ioStreamer.insertAttribute("generation", 3);
	for(unsigned i = 0; i < 2; ++i) {
		ioStreamer.openTag("Item");
		ioStreamer.insertAttribute("key", (i == 0) ? "processed" : "total-processed");
		ioStreamer.insertStringContent((i == 0) ? "100" : "400");
		ioStreamer.closeTag();
	}
	ioStreamer.openTag("Measure");
	ioStreamer.insertAttribute("id", "fitness");
	const char* lNames[] = {"Avg", "Std", "Max", "Min"};
	for(const char* lName : lNames) {
		ioStreamer.openTag(lName, false);
		ioStreamer.insertStringContent("0.123456789");
		ioStreamer.closeTag();
	}
	ioStreamer.closeTag();
	ioStreamer.insertComment("after the measure");
	ioStreamer.closeTag();
	ioStreamer.closeTag();
	ioStreamer.closeAll();
}

}

TEST_CASE("Beagle::XML::Streamer writes the same bytes with auto-flush on and off")
{
	std::ostringstream    lOn, lOff;
	Beagle::XML::Streamer lStreamerOn(lOn);
	Beagle::XML::Streamer lStreamerOff(lOff);
	CHECK(lStreamerOn.getAutoFlush());
	CHECK(lStreamerOff.getAutoFlush());
	lStreamerOff.setAutoFlush(false);
	CHECK_FALSE(lStreamerOff.getAutoFlush());
	writeStatsLikeDocument(lStreamerOn);
	writeStatsLikeDocument(lStreamerOff);
	CHECK(!lOn.str().empty());
	CHECK(lOn.str() == lOff.str());

	// One-line output (Object::serialize) as well.
	std::ostringstream    lOn0, lOff0;
	Beagle::XML::Streamer lStreamerOn0(lOn0, 0);
	Beagle::XML::Streamer lStreamerOff0(lOff0, 0);
	lStreamerOff0.setAutoFlush(false);
	writeStatsLikeDocument(lStreamerOn0);
	writeStatsLikeDocument(lStreamerOff0);
	CHECK(lOn0.str() == lOff0.str());
}

TEST_CASE("Beagle::XML::Streamer flushes after each printed element only with auto-flush on")
{
	FlushRecorderBuf      lBufOn;
	std::ostream          lStreamOn(&lBufOn);
	Beagle::XML::Streamer lStreamerOn(lStreamOn);
	writeStatsLikeDocument(lStreamerOn);
	CHECK(lBufOn.mPending.empty());
	CHECK(lBufOn.mSyncs > 10);  // the header and each printed closing

	FlushRecorderBuf      lBufOff;
	std::ostream          lStreamOff(&lBufOff);
	Beagle::XML::Streamer lStreamerOff(lStreamOff);
	lStreamerOff.setAutoFlush(false);
	writeStatsLikeDocument(lStreamerOff);
	CHECK(lBufOff.mSyncs == 0);
	CHECK(lBufOff.mVisible.empty());
	lStreamOff.flush();
	CHECK(lBufOff.mVisible == lBufOn.mVisible);

	// Turned back on: the next printed element flushes everything pending.
	FlushRecorderBuf      lBufBack;
	std::ostream          lStreamBack(&lBufBack);
	Beagle::XML::Streamer lStreamerBack(lStreamBack);
	lStreamerBack.setAutoFlush(false);
	lStreamerBack.insertHeader();
	lStreamerBack.openTag("A");
	lStreamerBack.openTag("B", false);
	lStreamerBack.closeTag();
	CHECK(lBufBack.mSyncs == 0);
	lStreamerBack.setAutoFlush(true);
	lStreamerBack.openTag("C", false);
	lStreamerBack.closeTag();
	CHECK(lBufBack.mSyncs == 1);
	CHECK(lBufBack.mPending.empty());
	CHECK(lBufBack.mVisible == "<?xml version=\"1.0\"?>\n<A>\n  <B/>\n  <C/>\n");
}
