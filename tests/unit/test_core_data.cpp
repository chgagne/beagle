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

// Core data and I/O (Phase 10, PR D): the logger's entries and XML devices,
// the compound assignments of the numeric wrappers, the readers of matrices,
// vectors, wrappers, statistics, maps, vivariums, histories, individual bags
// and CSV data sets, the XML finder, the string hash and the bound-check
// assertion. Each case reproduces a defect logged by the PR C writers (ledger
// tags in the comments): the reader must refuse malformed input with a Beagle
// exception, or keep the value it was given.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace core_data_test
{

Beagle::XML::Node stringNode(const std::string& inValue)
{
	return Beagle::XML::Node(inValue, Beagle::XML::eString);
}

Beagle::System::Handle makeBitStrSystem()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(8));
	return lSystem;
}

Beagle::Context::Handle makeContext(Beagle::System::Handle ioSystem)
{
	Beagle::Context::Handle lContext = new Beagle::Context;
	lContext->setSystemHandle(ioSystem);
	return lContext;
}

// A bit string individual of the system's concept (4 bits), with no fitness.
Beagle::Individual::Handle makeIndividual(Beagle::System& ioSystem)
{
	Beagle::Individual::Handle lIndividual = Beagle::castHandleT<Beagle::Individual>(
		ioSystem.getFactory().getConceptAllocator("Individual")->allocate());
	Beagle::BitStr::BitString::Handle lGenotype = Beagle::castHandleT<Beagle::BitStr::BitString>(
		ioSystem.getFactory().getConceptAllocator("Genotype")->allocate());
	for(int i = 0; i < 4; ++i) lGenotype->push_back(true);
	lIndividual->push_back(lGenotype);
	return lIndividual;
}

// The individual inIndividual written as XML text.
std::string writeIndividual(const Beagle::Individual& inIndividual)
{
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		inIndividual.write(lStreamer, false);
	}
	return lOSS.str();
}

// A temporary file holding inText, removed by the destructor.
struct TempFile
{
	std::string mPath;
	TempFile(const std::string& inName, const std::string& inText) :
		mPath((std::filesystem::temp_directory_path() / inName).string())
	{
		std::ofstream lOut(mPath.c_str());
		lOut << inText;
	}
	~TempFile()
	{
		std::remove(mPath.c_str());
	}
};

// Runs inBody with std::cout captured; returns what was written.
template <class Function>
std::string captureCout(Function inBody)
{
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		inBody();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	return lCapture.str();
}

// The text of inObject written by its own write() method.
template <class T>
std::string writeObject(const T& inObject)
{
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		inObject.write(lStreamer, false);
	}
	return lOSS.str();
}

// Sets lg.console.level.
void setConsoleLevel(Beagle::System& ioSystem, unsigned int inLevel)
{
	Beagle::Object::Handle lLevel = ioSystem.getRegister().getEntry("lg.console.level");
	Beagle::castHandleT<Beagle::UInt>(lLevel)->setWrappedValue(inLevel);
}

// A system with a console-only logger, whose console level is inConsoleLevel at init().
Beagle::System::Handle makeConsoleSystem(unsigned int inConsoleLevel)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->registerComponentParams();
	Beagle::Object::Handle lFileName = lSystem->getRegister().getEntry("lg.file.name");
	Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
	setConsoleLevel(*lSystem, inConsoleLevel);
	lSystem->initComponents();
	return lSystem;
}

}  // namespace core_data_test

using namespace core_data_test;


// [Core-4] Two objects streamed into an empty entry: the first one was replaced
// by the second and never logged.
TEST_CASE("Logger::Entry logs every object streamed into it")
{
	const std::string lOut = captureCout([] {
		Beagle::System::Handle lSystem = makeConsoleSystem(2);
		Beagle::String         lFirst("first-object");
		Beagle::String         lSecond("second-object");
		{
			Beagle::Logger::Entry lEntry(lSystem->getLogger(), Beagle::Logger::eBasic, "file", "function");
			lEntry << lFirst;
			lEntry << lSecond;
		}
		lSystem->getLogger().terminate();
	});
	INFO(lOut);
	const std::string::size_type lFirst = lOut.find("first-object");
	const std::string::size_type lSecond = lOut.find("second-object");
	REQUIRE(lFirst != std::string::npos);
	REQUIRE(lSecond != std::string::npos);
	CHECK(lFirst < lSecond);
}


// [Core-4] A console level raised from 0 after init() wrote Log elements
// outside any XML document (no header, no Beagle and Logger elements).
TEST_CASE("LoggerXML opens the console document when the console is turned on after init")
{
	const std::string lOut = captureCout([] {
		Beagle::System::Handle lSystem = makeConsoleSystem(0);
		setConsoleLevel(*lSystem, 2);
		Beagle_LogBasicM(lSystem->getLogger(), "late-message");
		lSystem->getLogger().terminate();
	});
	INFO(lOut);
	const std::string::size_type lHeader = lOut.find("<?xml");
	const std::string::size_type lLogger = lOut.find("<Logger>");
	const std::string::size_type lMessage = lOut.find("<Log>late-message</Log>");
	const std::string::size_type lEnd = lOut.find("</Beagle>");
	REQUIRE(lMessage != std::string::npos);
	REQUIRE(lHeader != std::string::npos);
	REQUIRE(lLogger != std::string::npos);
	REQUIRE(lEnd != std::string::npos);
	CHECK(lHeader < lLogger);
	CHECK(lLogger < lMessage);
	CHECK(lMessage < lEnd);
}


// [Core-4] Turning the console off after init() left its document unclosed.
TEST_CASE("LoggerXML closes the console document when the console is turned off after init")
{
	const std::string lOut = captureCout([] {
		Beagle::System::Handle lSystem = makeConsoleSystem(2);
		Beagle_LogBasicM(lSystem->getLogger(), "early-message");
		setConsoleLevel(*lSystem, 0);
		lSystem->getLogger().terminate();
	});
	INFO(lOut);
	CHECK(lOut.find("<Log>early-message</Log>") != std::string::npos);
	CHECK(lOut.find("</Beagle>") != std::string::npos);
}


// [Core-4] [Core-6] [Core-1] operator/= with a fundamental right operand
// returned a copy, unlike the other compound assignments; Double and Float
// returned copies for all of them.
TEST_CASE("The compound assignments of the numeric wrappers return a reference")
{
	Beagle::Char   lChar(8);
	Beagle::UChar  lUChar(8);
	Beagle::Short  lShort(8);
	Beagle::UShort lUShort(8);
	Beagle::Int    lInt(8);
	Beagle::UInt   lUInt(8);
	Beagle::Long   lLong(8);
	Beagle::ULong  lULong(8);
	Beagle::Float  lFloat(8.f);
	Beagle::Double lDouble(8.);
	CHECK(std::is_lvalue_reference<decltype(lChar /= char(2))>::value);
	CHECK(std::is_lvalue_reference<decltype(lUChar /= (unsigned char)2)>::value);
	CHECK(std::is_lvalue_reference<decltype(lShort /= short(2))>::value);
	CHECK(std::is_lvalue_reference<decltype(lUShort /= (unsigned short)2)>::value);
	CHECK(std::is_lvalue_reference<decltype(lInt /= 2)>::value);
	CHECK(std::is_lvalue_reference<decltype(lUInt /= 2u)>::value);
	CHECK(std::is_lvalue_reference<decltype(lLong /= 2l)>::value);
	CHECK(std::is_lvalue_reference<decltype(lULong /= 2ul)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat += 2.f)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat += lFloat)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat -= 2.f)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat -= lFloat)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat *= 2.f)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat *= lFloat)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat /= 2.f)>::value);
	CHECK(std::is_lvalue_reference<decltype(lFloat /= lFloat)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble += 2.)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble += lDouble)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble -= 2.)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble -= lDouble)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble *= 2.)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble *= lDouble)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble /= 2.)>::value);
	CHECK(std::is_lvalue_reference<decltype(lDouble /= lDouble)>::value);
	// The value itself is changed in place.
	lInt /= 2;
	CHECK(lInt.getWrappedValue() == 4);
	lDouble /= 2.;
	CHECK(lDouble.getWrappedValue() == 4.);
}


// [Core-4] A trailing ';' threw std::runtime_error, not a Beagle exception.
TEST_CASE("Matrix::parse refuses a malformed matrix with a Beagle::IOException")
{
	Beagle::Matrix    lMatrix;
	Beagle::XML::Node lTrailing = stringNode("1,2;3,4;");
	CHECK_THROWS_AS(lMatrix.read(Beagle::XML::ConstIterator(&lTrailing)), Beagle::IOException);
	Beagle::XML::Node lRagged = stringNode("1,2;3");
	CHECK_THROWS_AS(lMatrix.read(Beagle::XML::ConstIterator(&lRagged)), Beagle::IOException);
	Beagle::XML::Node lGood = stringNode("1,2;3,4");
	lMatrix.read(Beagle::XML::ConstIterator(&lGood));
	CHECK(lMatrix.eigen().rows() == 2);
	CHECK(lMatrix.eigen().cols() == 2);
}


// [Core-2] A Double holding inf or nan was written as `inf` / `nan`, text that
// the strict read refused: a milestone holding one could not be read back.
TEST_CASE("Double, DoubleArray and Vector read back the non-finite values they write")
{
	const double lInf = std::numeric_limits<double>::infinity();
	const double lNaN = std::numeric_limits<double>::quiet_NaN();
	for(double lValue : {lInf, -lInf, lNaN, -lNaN}) {
		Beagle::Double    lWritten(lValue);
		const std::string lText = writeObject(lWritten);
		INFO(lText);
		Beagle::XML::Node lNode = stringNode(lText);
		Beagle::Double    lRead(1.);
		REQUIRE_NOTHROW(lRead.read(Beagle::XML::ConstIterator(&lNode)));
		if(std::isnan(lValue))
			CHECK(std::isnan(lRead.getWrappedValue()));
		else
			CHECK(lRead.getWrappedValue() == lValue);
	}
	// The written text is the same on every platform.
	CHECK(writeObject(Beagle::Double(lInf)) == "inf");
	CHECK(writeObject(Beagle::Double(-lInf)) == "-inf");
	CHECK(writeObject(Beagle::Double(lNaN)) == "nan");
	CHECK(writeObject(Beagle::Double(-lNaN)) == "nan");
	CHECK(writeObject(Beagle::Float(float(-lInf))) == "-inf");

	Beagle::DoubleArray lArray;
	lArray.push_back(1.5);
	lArray.push_back(lInf);
	lArray.push_back(lNaN);
	lArray.push_back(-lInf);
	const std::string lArrayText = writeObject(lArray);
	INFO(lArrayText);
	CHECK(lArrayText == "1.5,inf,nan,-inf");
	Beagle::XML::Node   lArrayNode = stringNode(lArrayText);
	Beagle::DoubleArray lArrayRead;
	REQUIRE_NOTHROW(lArrayRead.read(Beagle::XML::ConstIterator(&lArrayNode)));
	REQUIRE(lArrayRead.size() == 4);
	CHECK(lArrayRead[0] == 1.5);
	CHECK(lArrayRead[1] == lInf);
	CHECK(std::isnan(lArrayRead[2]));
	CHECK(lArrayRead[3] == -lInf);

	Beagle::Vector lVector(3, 2.);
	lVector.eigen()[1] = lNaN;
	lVector.eigen()[2] = -lInf;
	const std::string lVectorText = writeObject(lVector);
	INFO(lVectorText);
	Beagle::XML::Node lVectorNode = stringNode(lVectorText);
	Beagle::Vector    lVectorRead;
	REQUIRE_NOTHROW(lVectorRead.read(Beagle::XML::ConstIterator(&lVectorNode)));
	REQUIRE(lVectorRead.eigen().size() == 3);
	CHECK(lVectorRead.eigen()[0] == 2.);
	CHECK(std::isnan(lVectorRead.eigen()[1]));
	CHECK(lVectorRead.eigen()[2] == -lInf);

	// Other words are still refused.
	Beagle::XML::Node lBad = stringNode("infinity");
	Beagle::Double    lBadRead(1.);
	CHECK_THROWS_AS(lBadRead.read(Beagle::XML::ConstIterator(&lBad)), Beagle::IOException);
	CHECK(lBadRead.getWrappedValue() == 1.);
}


// [Core-6] A String read only the first word of its text: lg.file.name
// "my log.xml" became "my".
TEST_CASE("String::read keeps the whole text, without the blanks around it")
{
	Beagle::String    lString;
	Beagle::XML::Node lNode = stringNode("  my log.xml \n");
	lString.read(Beagle::XML::ConstIterator(&lNode));
	CHECK(lString.getWrappedValue() == "my log.xml");

	Beagle::String    lWritten("two words");
	Beagle::XML::Node lRound = stringNode(writeObject(lWritten));
	Beagle::String    lRead;
	lRead.read(Beagle::XML::ConstIterator(&lRound));
	CHECK(lRead.getWrappedValue() == "two words");
}


// [Core-6] Stats read with valid="no" kept the previous identifier, generation
// and population size.
TEST_CASE("Stats::readWithContext of invalid stats resets the header")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	Beagle::Stats           lStats;
	{
		std::istringstream    lStream("<Stats id=\"deme0\" generation=\"5\" popsize=\"20\"/>");
		Beagle::XML::Document lDocument(lStream);
		lStats.readWithContext(lDocument.getFirstDataTag(), *lContext);
	}
	REQUIRE(lStats.getGeneration() == 5);
	std::istringstream    lStream("<Stats valid=\"no\"/>");
	Beagle::XML::Document lDocument(lStream);
	lStats.readWithContext(lDocument.getFirstDataTag(), *lContext);
	CHECK_FALSE(lStats.isValid());
	CHECK(lStats.getID() == "");
	CHECK(lStats.getGeneration() == 0);
	CHECK(lStats.getPopSize() == 0);
}


// [Core-6 rev] Two Item elements with the same key: the first was kept and the
// second silently dropped.
TEST_CASE("Stats::readWithContext refuses two items with the same key")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	Beagle::Stats           lStats;
	std::istringstream      lStream(
		"<Stats generation=\"1\" popsize=\"2\"><Item key=\"a\">1</Item><Item key=\"a\">2</Item></Stats>");
	Beagle::XML::Document lDocument(lStream);
	CHECK_THROWS_AS(lStats.readWithContext(lDocument.getFirstDataTag(), *lContext), Beagle::IOException);
}


// [Core-7] Vector::read read a non-number as 0 and dropped the rest of the
// text, without an error.
TEST_CASE("Vector::read refuses an element that is not a number")
{
	for(const char* lText : {"1;abc;3", "1;2x;3", "1;;3", ";1"}) {
		INFO(lText);
		Beagle::Vector    lVector;
		Beagle::XML::Node lNode = stringNode(lText);
		CHECK_THROWS_AS(lVector.read(Beagle::XML::ConstIterator(&lNode)), Beagle::IOException);
	}
	Beagle::Vector    lVector;
	Beagle::XML::Node lNode = stringNode(" 1; 2.5 ,-3e2;");
	lVector.read(Beagle::XML::ConstIterator(&lNode));
	REQUIRE(lVector.eigen().size() == 3);
	CHECK(lVector.eigen()[0] == 1.);
	CHECK(lVector.eigen()[1] == 2.5);
	CHECK(lVector.eigen()[2] == -300.);
}


// [Core-7] With two '//' in a path, a node reachable along two routes was
// returned once per route.
TEST_CASE("XML::ConstFinder returns each match once")
{
	std::istringstream       lStream("<A><B><B><C/></B></B></A>");
	Beagle::XML::Document    lDocument(lStream);
	Beagle::XML::ConstFinder lFinder(lDocument.getFirstDataTag());
	unsigned int             lCount = 0;
	for(Beagle::XML::ConstIterator lPos = lFinder.find("//B//C"); lPos; lPos = lFinder.findNext()) ++lCount;
	CHECK(lCount == 1);
}


// [Core-7] A vivarium with several Population children kept the last one.
TEST_CASE("Vivarium::readWithContext refuses several Population elements")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	std::istringstream      lStream(
		"<Vivarium><Population><Deme><Population/></Deme></Population>"
		"<Population><Deme><Population/></Deme><Deme><Population/></Deme></Population></Vivarium>");
	Beagle::XML::Document lDocument(lStream);
	Beagle::Vivarium      lVivarium;
	CHECK_THROWS_AS(lVivarium.readWithContext(lDocument.getFirstDataTag(), *lContext), Beagle::IOException);
}


// [Core-3] History::trace indexed past the end of the traces for an ID or a
// variation beyond the next one.
TEST_CASE("History::trace refuses an ID or a variation that skips ahead")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::History::Handle lHistory = new Beagle::History;
	lHistory->registerParams(*lSystem);
	Beagle::Context::Handle lContext = makeContext(lSystem);

	Beagle::Individual::Handle lIndividual = makeIndividual(*lSystem);
	lIndividual->addMember(new Beagle::HistoryID(5, 0));
	CHECK_THROWS_AS(lHistory->trace(*lContext, std::vector<Beagle::HistoryID>(), lIndividual, "Op", "init"),
	                Beagle::RunTimeException);

	Beagle::Individual::Handle lSecond = makeIndividual(*lSystem);
	lHistory->allocateID(*lSecond);
	lHistory->trace(*lContext, std::vector<Beagle::HistoryID>(), lSecond, "Op", "init");
	Beagle::HistoryID::Handle lHID = Beagle::castHandleT<Beagle::HistoryID>(lSecond->getMember("HistoryID"));
	for(int i = 0; i < 3; ++i) lHID->incrementVar();
	CHECK_THROWS_AS(lHistory->trace(*lContext, std::vector<Beagle::HistoryID>(), lSecond, "Op", "mutation"),
	                Beagle::RunTimeException);
}


// [Core-3] A second operation on the same pair (same ID and variation) dropped
// the copy of the changed individual: the record kept the earlier copy.
TEST_CASE("History::trace stores the copy made by a second operation on the same variation")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::History::Handle lHistory = new Beagle::History;
	lHistory->registerParams(*lSystem);
	Beagle::Context::Handle lContext = makeContext(lSystem);

	Beagle::Individual::Handle lIndividual = makeIndividual(*lSystem);
	lHistory->allocateID(*lIndividual);
	lHistory->trace(*lContext, std::vector<Beagle::HistoryID>(), lIndividual, "InitOp", "initialization");
	// Changed again without a new variation, fitness still invalid.
	Beagle::BitStr::BitString::Handle lGenotype = Beagle::castHandleT<Beagle::BitStr::BitString>((*lIndividual)[0]);
	(*lGenotype)[0] = false;
	lHistory->trace(*lContext, std::vector<Beagle::HistoryID>(), lIndividual, "MutOp", "mutation");

	Beagle::HistoryEntry::Handle lEntry = (*lHistory->getTraces()[0])[0];
	REQUIRE(lEntry->getIndividual().getPointer() != nullptr);
	Beagle::BitStr::BitString::Handle lStored =
		Beagle::castHandleT<Beagle::BitStr::BitString>((*lEntry->getIndividual())[0]);
	CHECK((*lStored)[0] == false);
}


// [Core-3] An IndividualBag element without children left the bag unchanged.
TEST_CASE("IndividualBag::readWithContext of an empty element empties the bag")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	Beagle::IndividualBag   lBag;
	lBag.push_back(makeIndividual(*lSystem));
	std::istringstream    lStream("<IndividualBag></IndividualBag>");
	Beagle::XML::Document lDocument(lStream);
	lBag.readWithContext(lDocument.getFirstDataTag(), *lContext);
	CHECK(lBag.size() == 0);
}


// [Core-3] With the default tag Deme, readFromFile found the deme of a
// milestone but read nothing: the individuals are in its Population child.
TEST_CASE("IndividualBag::readFromFile reads the individuals of a milestone deme")
{
	Beagle::System::Handle     lSystem = makeBitStrSystem();
	Beagle::Individual::Handle lIndividual = makeIndividual(*lSystem);
	const std::string          lText = writeIndividual(*lIndividual);
	TempFile                   lFile("beagle-test-bag-milestone.xml",
	                                 "<Beagle><Vivarium><Population><Deme><HallOfFame/><Population>" + lText + lText + lText +
	                                     "</Population></Deme></Population></Vivarium></Beagle>");
	Beagle::IndividualBag      lBag;
	CHECK(lBag.readFromFile(lFile.mPath, *lSystem));
	CHECK(lBag.size() == 3);
}


// [Core-3] HashString: the same values as before, computed without an
// unaligned 16-bit load, and without the get16bits macro leaking out of the header.
TEST_CASE("HashString values are unchanged and get16bits is not defined")
{
	Beagle::HashString lHash;
	CHECK(lHash("") == 0u);
	CHECK(lHash("a") == 291415938u);
	CHECK(lHash("ab") == 1366002500u);
	CHECK(lHash("abc") == 3535673738u);
	CHECK(lHash("abcd") == 3671636187u);
	CHECK(lHash("ec.pop.size") == 1526653117u);
	CHECK(lHash("Beagle::GP::Add") == 2956126445u);
	CHECK(lHash("\xc3\xa9t\xc3\xa9") == 454954888u);
	// Same value at an odd address.
	const std::string lPadded = "xec.pop.size";
	CHECK(lHash(std::string(lPadded.data() + 1, lPadded.size() - 1)) == 1526653117u);
#ifdef get16bits
	const bool lMacroDefined = true;
#else
	const bool lMacroDefined = false;
#endif
	CHECK_FALSE(lMacroDefined);
}


// [Core-3] A Parent element without its id or var attribute read as pair (0, 0).
TEST_CASE("HistoryEntry::read refuses a Parent without id or var")
{
	for(const char* lText : {"<Entry var=\"0\" generation=\"1\"><Parent var=\"0\"/></Entry>",
	                         "<Entry var=\"0\" generation=\"1\"><Parent id=\"3\"/></Entry>"}) {
		INFO(lText);
		std::istringstream    lStream(lText);
		Beagle::XML::Document lDocument(lStream);
		Beagle::HistoryEntry  lEntry;
		CHECK_THROWS_AS(lEntry.read(lDocument.getFirstDataTag()), Beagle::IOException);
	}
}


// [Core-4 rev] An entry whose key holds a NULL handle was dereferenced.
TEST_CASE("Map::read refuses an entry whose value is NULL")
{
	Beagle::Map lMap;
	lMap["key"] = NULL;
	std::istringstream    lStream("<Map><Entry key=\"key\">1</Entry></Map>");
	Beagle::XML::Document lDocument(lStream);
	CHECK_THROWS_AS(lMap.read(lDocument.getFirstDataTag()), Beagle::IOException);
}


// [Core-2 rev] [Core-1 rev] The CSV readers accepted malformed lines silently:
// a non-number ended the line with target 0, a blank before a comma ended the
// inputs.
TEST_CASE("DataSetRegression and DataSetClassification readCSV refuse a malformed line")
{
	for(const char* lText : {"1,2,3\n1,abc,3\n", "1,2x,3\n", "1,,3\n", "1,2,\n", "abc\n"}) {
		INFO(lText);
		{
			std::istringstream        lIS(lText);
			Beagle::DataSetRegression lData;
			CHECK_THROWS_AS(lData.readCSV(lIS), Beagle::IOException);
		}
		{
			std::istringstream            lIS(lText);
			Beagle::DataSetClassification lData;
			CHECK_THROWS_AS(lData.readCSV(lIS), Beagle::IOException);
		}
	}
	// Blanks around values and a CRLF line end are accepted.
	std::istringstream        lIS("0.5 , 1,2\r\n3,4 ,5 \n");
	Beagle::DataSetRegression lData;
	lData.readCSV(lIS);
	REQUIRE(lData.size() == 2);
	REQUIRE(lData[0].second.eigen().size() == 2);
	CHECK(lData[0].second.eigen()[0] == 0.5);
	CHECK(lData[0].second.eigen()[1] == 1.);
	CHECK(lData[0].first == 2.);
	CHECK(lData[1].first == 5.);
}


#ifndef BEAGLE_NDEBUG
// [Core-1 rev] Beagle_BoundCheckAssertM expanded to two if statements: as the
// body of an if, only the lower-bound check was guarded.
TEST_CASE("The assertion macros are single statements (Debug)")
{
	const auto lGuarded = [](bool inGuard, int inIndex) {
		if(inGuard) Beagle_BoundCheckAssertM(inIndex, 0, 2);
	};
	CHECK_NOTHROW(lGuarded(false, 5));
	CHECK_THROWS_AS(lGuarded(true, 5), Beagle::AssertException);
	int        lElse = 0;
	const auto lWithElse = [&lElse](bool inGuard) {
		if(inGuard)
			Beagle_AssertM(true);
		else
			lElse = 1;
	};
	lWithElse(true);
	CHECK(lElse == 0);
}
#endif


// Phase 10 PR D round 2: the class label was converted to int by truncation,
// so that 1.7 gave class 1 silently, and the XML id was read with str2int().
TEST_CASE("DataSetClassification refuses a class label that is not an integer")
{
	{
		std::istringstream            lIS("0.5,1\n0.25,1.0\n");
		Beagle::DataSetClassification lData;
		lData.readCSV(lIS);
		REQUIRE(lData.size() == 2);
		CHECK(lData[1].first == 1);
	}
	for(const char* lText : {"0.5,1.7\n", "0.5,-0.5\n", "0.5,1e10\n"}) {
		INFO(lText);
		std::istringstream            lIS(lText);
		Beagle::DataSetClassification lData;
		CHECK_THROWS_AS(lData.readCSV(lIS), Beagle::IOException);
	}
	Beagle::System::Handle lSystem = new Beagle::System;
	for(const char* lId : {"1.7", "x", "1x"}) {
		INFO(lId);
		std::istringstream            lStream(std::string("<DataSet><Data id=\"") + lId + "\">0.5</Data></DataSet>");
		Beagle::XML::Document         lDocument(lStream);
		Beagle::DataSetClassification lData("DataSet");
		CHECK_THROWS_AS(lData.readWithSystem(lDocument.getFirstDataTag(), *lSystem), Beagle::IOException);
	}
}
