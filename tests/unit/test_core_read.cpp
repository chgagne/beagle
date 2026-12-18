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

// Core evolution classes (Phase 10, PR B): reading vivariums, histories, halls
// of fame, data sets, statistics and evolver files from XML, and the evolver's
// command line. Each case reproduces a defect found in the Phase 10 review
// (ledger IDs in the comments): a malformed or unusual input must give the
// documented result or a Beagle exception, not a crash.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <new>
#include <sstream>
#include <string>
#include <vector>

// A named namespace, not an anonymous one: each commit of the series that
// added these cases used only some of the helpers.
namespace core_read_test
{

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

// A bit string individual of the system's concept (4 bits), with no fitness.
Beagle::Individual::Handle makeIndividual(Beagle::System& ioSystem)
{
	Beagle::Individual::Handle lIndividual = Beagle::castHandleT<Beagle::Individual>(
		ioSystem.getFactory().getConceptAllocator("Individual")->allocate());
	Beagle::BitStr::BitString::Handle lGenotype = Beagle::castHandleT<Beagle::BitStr::BitString>(
		ioSystem.getFactory().getConceptAllocator("Genotype")->allocate());
	// push_back rather than resize(4, true): GCC 13 (Release) reports a false
	// -Warray-bounds in std::vector<bool>::resize.
	for(int i = 0; i < 4; ++i) lGenotype->push_back(true);
	lIndividual->push_back(lGenotype);
	return lIndividual;
}

// Gives access to the protected members of the evolver used by the tests.
class TestEvolver : public Beagle::Evolver
{
public:
	using Beagle::Evolver::parseCommandLine;
	using Beagle::Evolver::readMilestone;
	using Beagle::Evolver::testIndividual;
};

// The message of the IOException thrown by inRead, or "" if none.
template <class Function>
std::string ioErrorOf(Function inRead)
{
	try {
		inRead();
	} catch(Beagle::IOException& inException) {
		return inException.getMessage();
	}
	return "";
}

}  // namespace core_read_test

using namespace core_read_test;


// B-001: a <Deme> without a type attribute is allocated from the Deme concept.
TEST_CASE("Vivarium::readWithContext reads a deme that has no type attribute")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	std::istringstream      lStream(
		"<Vivarium><Population><Deme><Population/></Deme><Deme><Population/></Deme></Population></Vivarium>");
	Beagle::XML::Document lDocument(lStream);
	Beagle::Vivarium      lVivarium;
	lVivarium.readWithContext(lDocument.getFirstDataTag(), *lContext);
	CHECK(lVivarium.size() == 2);
}


// coreB-02: tracing an individual that has no fitness yet (as InitializationOp
// does for a new individual) stores a copy of it, and a later trace of it with
// a valid fitness does not dereference the copy's missing fitness.
TEST_CASE("History::trace accepts an individual with no fitness")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::History::Handle lHistory = new Beagle::History;
	lHistory->registerParams(*lSystem);
	Beagle::Context::Handle lContext = makeContext(lSystem);

	Beagle::Individual::Handle lIndividual = makeIndividual(*lSystem);
	REQUIRE(lIndividual->getFitness().getPointer() == nullptr);
	lHistory->allocateID(*lIndividual);
	lHistory->trace(*lContext, std::vector<Beagle::HistoryID>(), lIndividual, "InitOp", "initialization");
	REQUIRE(lHistory->getTraces().size() == 1);
	Beagle::HistoryTrace::Handle lTrace = lHistory->getTraces()[0];
	REQUIRE(lTrace->size() == 1);
	Beagle::HistoryEntry::Handle lEntry = (*lTrace)[0];
	CHECK(lEntry->getIndividual().getPointer() != nullptr);

	lIndividual->setFitness(new Beagle::EC::FitnessSimple(1.0));
	lHistory->trace(*lContext, std::vector<Beagle::HistoryID>(), lIndividual, "EvalOp", "evaluation");
	Beagle::Individual::Handle lStored = lEntry->getIndividual();
	REQUIRE(lStored.getPointer() != nullptr);
	REQUIRE(lStored->getFitness().getPointer() != nullptr);
	CHECK(lStored->getFitness()->isValid());
}


// R3-5 (coreB-15): History::readWithSystem stops with an IOException, not an
// out-of-range access, when an individual's history ID names no entry of the
// traces read.
TEST_CASE("History::readWithSystem rejects an individual whose ID has no trace entry")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::History::Handle lHistory = new Beagle::History;
	lHistory->registerParams(*lSystem);
	Beagle::Context::Handle    lContext = makeContext(lSystem);
	Beagle::Individual::Handle lIndividual = makeIndividual(*lSystem);
	lHistory->allocateID(*lIndividual);
	lHistory->trace(*lContext, std::vector<Beagle::HistoryID>(), lIndividual, "InitOp", "initialization");
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lHistory->write(lStreamer, false);
	}
	const std::string lText = lOSS.str();
	REQUIRE(lText.find("idfirst=\"0\"") != std::string::npos);

	// The history as written reads back.
	{
		std::istringstream      lStream(lText);
		Beagle::XML::Document   lDocument(lStream);
		Beagle::History::Handle lRead = new Beagle::History;
		lRead->registerParams(*lSystem);
		lRead->readWithSystem(lDocument.getFirstDataTag(), *lSystem);
		REQUIRE(lRead->getTraces().size() == 1);
		Beagle::HistoryTrace::Handle lTrace = lRead->getTraces()[0];
		REQUIRE(lTrace->size() == 1);
		Beagle::HistoryEntry::Handle lEntry = (*lTrace)[0];
		CHECK(lEntry->getIndividual().getPointer() != nullptr);
	}

	// The same individual with a first trace ID past its own ID (no trace for it), or
	// with no trace at all.
	std::string lPastFirst = lText;
	lPastFirst.replace(lPastFirst.find("idfirst=\"0\""), 11, "idfirst=\"5\"");
	std::string       lNoTrace = lText;
	const std::size_t lBegin = lNoTrace.find("<Trace");
	const std::size_t lEnd = lNoTrace.find("</Trace>") + std::string("</Trace>").size();
	REQUIRE(lBegin != std::string::npos);
	lNoTrace.erase(lBegin, lEnd - lBegin);
	for(const std::string& lBad : {lPastFirst, lNoTrace}) {
		CAPTURE(lBad);
		std::istringstream      lStream(lBad);
		Beagle::XML::Document   lDocument(lStream);
		Beagle::History::Handle lRead = new Beagle::History;
		lRead->registerParams(*lSystem);
		CHECK(ioErrorOf([&] { lRead->readWithSystem(lDocument.getFirstDataTag(), *lSystem); }).find("inconsistent history") != std::string::npos);
	}
}


// coreB-05: a <Trace> without an id attribute has the dummy individual ID.
TEST_CASE("HistoryTrace::read gives the dummy ID to a trace without an id")
{
	std::istringstream    lStream("<Trace deme=\"2\"/>");
	Beagle::XML::Document lDocument(lStream);
	Beagle::HistoryTrace  lTrace;
	lTrace.read(lDocument.getFirstDataTag());
	CHECK(lTrace.getDemeID() == 2);
	CHECK(lTrace.getIndividualID() == Beagle::HistoryID::eDummyID);
}


// coreB-14: a default-constructed trace or entry has defined members. Built in
// storage filled with a pattern, so that a member left uninitialised shows.
TEST_CASE("HistoryTrace and HistoryEntry initialise their members")
{
	{
		alignas(Beagle::HistoryTrace) unsigned char lStorage[sizeof(Beagle::HistoryTrace)];
		std::fill(lStorage, lStorage + sizeof(lStorage), static_cast<unsigned char>(0x5A));
		Beagle::HistoryTrace* lTrace = new(lStorage) Beagle::HistoryTrace;
		CHECK(lTrace->getDemeID() == 0);
		CHECK(lTrace->getIndividualID() == Beagle::HistoryID::eDummyID);
		lTrace->~HistoryTrace();
	}
	{
		alignas(Beagle::HistoryEntry) unsigned char lStorage[sizeof(Beagle::HistoryEntry)];
		std::fill(lStorage, lStorage + sizeof(lStorage), static_cast<unsigned char>(0x5A));
		Beagle::HistoryEntry* lEntry = new(lStorage) Beagle::HistoryEntry;
		CHECK(lEntry->getGeneration() == 0);
		CHECK(lEntry->getIndividualVar() == 0);
		lEntry->~HistoryEntry();
	}
	{
		alignas(Beagle::HistoryEntry) unsigned char lStorage[sizeof(Beagle::HistoryEntry)];
		std::fill(lStorage, lStorage + sizeof(lStorage), static_cast<unsigned char>(0x5A));
		Beagle::HistoryEntry* lEntry =
			new(lStorage) Beagle::HistoryEntry(std::vector<Beagle::HistoryID>(), "Op", "action");
		CHECK(lEntry->getGeneration() == 0);
		CHECK(lEntry->getIndividualVar() == 0);
		lEntry->~HistoryEntry();
	}
}


// coreB-03: a file with two <Evolver> elements reads both (the second one
// replaces the operator sets of the first), as readMilestone does.
TEST_CASE("Evolver::readFromFile reads a file with several evolvers")
{
	Beagle::System::Handle lSystem = makeBitStrSystem();
	Beagle::Evolver        lEvolver;
	TempFile               lFile("beagle-test-two-evolvers.conf",
	                             "<Beagle>"
	                             "<Evolver><BootStrapSet><BitStr-InitUniformOp/></BootStrapSet><MainLoopSet/></Evolver>"
	                             "<Evolver><MainLoopSet><BitStr-MutationFlipBitOp/></MainLoopSet></Evolver>"
	                             "</Beagle>");
	lEvolver.readFromFile(lFile.mPath, *lSystem);
	REQUIRE(lEvolver.getBootStrapSet().size() == 1);
	CHECK(lEvolver.getBootStrapSet()[0]->getName() == "BitStr-InitUniformOp");
	REQUIRE(lEvolver.getMainLoopSet().size() == 1);
	CHECK(lEvolver.getMainLoopSet()[0]->getName() == "BitStr-MutationFlipBitOp");
}


// coreB-04: IndividualBag::readFromFile reads the individuals inside the
// first element named inBagTag, with a context of the system's Context concept.
TEST_CASE("IndividualBag::readFromFile reads the individuals of the named tag")
{
	Beagle::System::Handle     lSystem = makeBitStrSystem();
	Beagle::Individual::Handle lIndividual = makeIndividual(*lSystem);
	const std::string          lText = writeIndividual(*lIndividual);
	TempFile                   lFile("beagle-test-bag.xml",
	                                 "<Beagle><Other/><Deme>" + lText + lText + "</Deme></Beagle>");
	Beagle::IndividualBag      lBag;
	CHECK(lBag.readFromFile(lFile.mPath, *lSystem));
	CHECK(lBag.size() == 2);
	CHECK_FALSE(lBag.readFromFile(lFile.mPath, *lSystem, "NoSuchTag"));
}


// coreB-07: an object that is not a breeder operator (or not an operator at
// all) in a breeder tree or an operator set stops the read with an
// IOException, in Release as in Debug.
TEST_CASE("Breeder trees and operator sets reject objects of the wrong type")
{
	Beagle::System::Handle lSystem = makeBitStrSystem();
	auto                   lReadStrategy = [&](const std::string& inXML) {
		std::istringstream                    lStream(inXML);
		Beagle::XML::Document                 lDocument(lStream);
		Beagle::XML::ConstIterator            lPos = lDocument.getFirstDataTag();
		Beagle::ReplacementStrategyOp::Handle lOp = Beagle::castHandleT<Beagle::ReplacementStrategyOp>(
			lSystem->getFactory().getAllocator(lPos->getValue())->allocate());
		lOp->setName(lPos->getValue());
		lOp->readWithSystem(lPos, *lSystem);
	};
	auto lReadNode = [&](const std::string& inXML) {
		std::istringstream          lStream(inXML);
		Beagle::XML::Document       lDocument(lStream);
		Beagle::BreederNode::Handle lNode = new Beagle::BreederNode;
		lNode->readWithSystem(lDocument.getFirstDataTag(), *lSystem);
	};
	auto lReadEvolver = [&](const std::string& inXML) {
		std::istringstream    lStream(inXML);
		Beagle::XML::Document lDocument(lStream);
		Beagle::Evolver       lEvolver;
		lEvolver.readWithSystem(lDocument.getFirstDataTag(), *lSystem);
	};

	// ReplacementStrategyOp::readWithSystem, top of the tree
	CHECK(ioErrorOf([&] { lReadStrategy("<MuPlusLambdaOp><TermMaxGenOp/></MuPlusLambdaOp>"); }).find("Operator 'TermMaxGenOp' is not a breeder operator!") != std::string::npos);
	CHECK(ioErrorOf([&] { lReadStrategy("<MuPlusLambdaOp><Beagle::Int/></MuPlusLambdaOp>"); }).find("Operator 'Beagle::Int' is not a breeder operator!") != std::string::npos);
	// BreederNode::readWithSystem, a child of a node
	CHECK(ioErrorOf([&] { lReadStrategy("<MuPlusLambdaOp><BitStr-MutationFlipBitOp><TermMaxGenOp/></BitStr-MutationFlipBitOp></MuPlusLambdaOp>"); }).find("Operator 'TermMaxGenOp' is not a breeder operator!") != std::string::npos);
	CHECK(ioErrorOf([&] { lReadStrategy("<MuPlusLambdaOp><BitStr-MutationFlipBitOp><Beagle::Int/></BitStr-MutationFlipBitOp></MuPlusLambdaOp>"); }).find("Operator 'Beagle::Int' is not a breeder operator!") != std::string::npos);
	// BreederNode::readWithSystem, the node itself
	CHECK(ioErrorOf([&] { lReadNode("<TermMaxGenOp/>"); }).find("Operator 'TermMaxGenOp' is not a breeder operator!") != std::string::npos);
	CHECK(ioErrorOf([&] { lReadNode("<Beagle::Int/>"); }).find("Operator 'Beagle::Int' is not a breeder operator!") != std::string::npos);
	// Evolver::readWithSystem, both operator sets
	CHECK(ioErrorOf([&] { lReadEvolver("<Evolver><BootStrapSet><Beagle::Int/></BootStrapSet></Evolver>"); }).find("Object 'Beagle::Int' is not an operator!") != std::string::npos);
	CHECK(ioErrorOf([&] { lReadEvolver("<Evolver><MainLoopSet><Beagle::Int/></MainLoopSet></Evolver>"); }).find("Object 'Beagle::Int' is not an operator!") != std::string::npos);
}


// coreB-09: lines of any length are read; a line of 4095 characters (which
// filled the old 4096-byte buffer exactly) is not rejected, and a longer line
// neither is truncated nor ends the read.
TEST_CASE("DataSetRegression and DataSetClassification read long CSV lines")
{
	for(const unsigned int lLength : {4095U, 5001U}) {
		CAPTURE(lLength);
		// "0,0,...,0,7": lLength characters, the last value is the target.
		std::string lLong;
		while(lLong.size() + 1 < lLength) lLong += "0,";
		lLong += "7";
		REQUIRE(lLong.size() == lLength);
		const std::size_t lValues = std::count(lLong.begin(), lLong.end(), ',');
		{
			std::istringstream        lIS(lLong + "\n1,2,3\n");
			Beagle::DataSetRegression lData;
			lData.readCSV(lIS);
			REQUIRE(lData.size() == 2);
			CHECK(std::size_t(lData[0].second.eigen().size()) == lValues);
			CHECK(lData[0].first == 7.0);
			CHECK(lData[1].second.eigen().size() == 2);
			CHECK(lData[1].first == 3.0);
		}
		{
			std::istringstream            lIS(lLong + "\n1,2,3\n");
			Beagle::DataSetClassification lData;
			lData.readCSV(lIS);
			REQUIRE(lData.size() == 2);
			CHECK(std::size_t(lData[0].second.eigen().size()) == lValues);
			CHECK(lData[0].first == 7);
			CHECK(lData[1].first == 3);
		}
	}
}


// R3-1: readCSV skips blank lines, including the "\r" left by a CRLF line end
// (spambase.data ends with "\r\n\r\n\r\n": two entries with id 0 and no values).
TEST_CASE("DataSetRegression and DataSetClassification readCSV skip blank CRLF lines")
{
	const std::string lCSV = "1,2,3\r\n4,5,0\r\n\r\n \t\r\n\r\n";
	{
		std::istringstream        lIS(lCSV);
		Beagle::DataSetRegression lData;
		lData.readCSV(lIS);
		REQUIRE(lData.size() == 2);
		CHECK(lData[1].first == 0.0);
		CHECK(lData[1].second.eigen().size() == 2);
	}
	{
		std::istringstream            lIS(lCSV);
		Beagle::DataSetClassification lData;
		lData.readCSV(lIS);
		REQUIRE(lData.size() == 2);
		CHECK(lData[0].first == 3);
		CHECK(lData[1].second.eigen().size() == 2);
	}
}


// coreB-17, R3-1: an empty <Data/> reads as an entry without values. writeContent
// writes an entry without values that way (spambase.data ends with blank lines
// that readCSV keeps as such entries), so a milestone must read back what it wrote;
// before R3-1 the read stopped with "expected string content!", which made every
// spambase restart fail.
TEST_CASE("DataSetRegression and DataSetClassification read an empty Data element as an entry without values")
{
	Beagle::System::Handle lSystem = makeBitStrSystem();
	{
		std::istringstream        lStream("<DataSet size=\"2\"><Data target=\"1\"/><Data target=\"2\">3/4</Data></DataSet>");
		Beagle::XML::Document     lDocument(lStream);
		Beagle::DataSetRegression lData("DataSet");
		lData.readWithSystem(lDocument.getFirstDataTag(), *lSystem);
		REQUIRE(lData.size() == 2);
		CHECK(lData[0].first == 1.0);
		CHECK(lData[0].second.eigen().size() == 0);
		CHECK(lData[1].first == 2.0);
		REQUIRE(lData[1].second.eigen().size() == 2);
		CHECK(lData[1].second.eigen()[1] == 4.0);
	}
	{
		// Round trip of an entry without values, as readCSV makes from a blank line.
		Beagle::DataSetClassification lOut("DataSet");
		lOut.resize(2);
		lOut[0].first = 0;
		lOut[0].second.eigen().resize(0);
		lOut[1].first = 1;
		lOut[1].second.eigen().setConstant(2, 0.5);
		std::ostringstream    lOS;
		Beagle::XML::Streamer lStreamer(lOS);
		lOut.write(lStreamer, false);
		CHECK(lOS.str().find("<Data id=\"0\"/>") != std::string::npos);

		std::istringstream            lStream(lOS.str());
		Beagle::XML::Document         lDocument(lStream);
		Beagle::DataSetClassification lData("DataSet");
		lData.readWithSystem(lDocument.getFirstDataTag(), *lSystem);
		REQUIRE(lData.size() == 2);
		CHECK(lData[0].first == 0);
		CHECK(lData[0].second.eigen().size() == 0);
		CHECK(lData[1].first == 1);
		REQUIRE(lData[1].second.eigen().size() == 2);
		CHECK(lData[1].second.eigen()[0] == 0.5);
	}
}


// coreB-17: an empty <Avg/>, <Std/>, <Max/> or <Min/> reads as 0, like a
// measure that does not have the element.
TEST_CASE("Stats::readWithContext reads empty measure values as 0")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	std::istringstream      lStream(
		"<Stats generation=\"1\" popsize=\"2\"><Measure id=\"fitness\"><Avg/><Std/><Max>3</Max><Min/></Measure></Stats>");
	Beagle::XML::Document lDocument(lStream);
	Beagle::Stats         lStats;
	lStats.readWithContext(lDocument.getFirstDataTag(), *lContext);
	REQUIRE(lStats.size() == 1);
	CHECK(lStats[0].mAvg == 0.0);
	CHECK(lStats[0].mStd == 0.0);
	CHECK(lStats[0].mMax == 3.0);
	CHECK(lStats[0].mMin == 0.0);
}


// coreB-10 (coreA-04, evolver part): in a comma-separated -OB list, an option
// without a value does not take the value of the option before it.
TEST_CASE("Evolver::parseCommandLine does not carry a value to the next option")
{
	Beagle::System::Handle lSystem = makeBitStrSystem();
	TestEvolver            lEvolver;
	lEvolver.registerParams(*lSystem);
	char  lProgram[] = "program";
	char  lArgument[] = "-OBec.pop.size=7,ec.test.indi";
	char* lArgv[] = {lProgram, lArgument};
	lEvolver.parseCommandLine(*lSystem, 2, lArgv);
	Beagle::String::Handle lTestIndi =
		Beagle::castHandleT<Beagle::String>(lSystem->getRegister().getEntry("ec.test.indi"));
	REQUIRE(lTestIndi.getPointer() != nullptr);
	CHECK(lTestIndi->getWrappedValue() == "");
}


// coreB-11: a milestone whose root element is not <Beagle> stops with an
// IOException.
TEST_CASE("Evolver::readMilestone rejects a file without a Beagle root")
{
	Beagle::System::Handle lSystem = makeBitStrSystem();
	TestEvolver            lEvolver;
	TempFile               lFile("beagle-test-not-a-milestone.obm", "<Other><Evolver/></Other>");
	CHECK(ioErrorOf([&] { lEvolver.readMilestone(lFile.mPath, *lSystem); }).find("<Beagle>") != std::string::npos);
}


// coreB-12: ec.test.indi naming a file that cannot be opened or that holds no
// element, or a system with no evaluation operator, stops with an exception.
TEST_CASE("Evolver::testIndividual reports a missing file, an empty file and a missing evaluation operator")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	TestEvolver             lEvolver;
	lEvolver.registerParams(*lSystem);
	Beagle::String::Handle lTestIndi =
		Beagle::castHandleT<Beagle::String>(lSystem->getRegister().getEntry("ec.test.indi"));

	const std::string lMissing = (std::filesystem::temp_directory_path() / "beagle-test-no-such-indi.xml").string();
	std::remove(lMissing.c_str());
	lTestIndi->getWrappedValue() = lMissing;
	try {
		lEvolver.testIndividual(NULL, *lContext);
		FAIL("no exception for a missing file");
	} catch(Beagle::RunTimeException& inException) {
		CHECK(inException.getMessage().find("Could not open file") != std::string::npos);
	}

	TempFile lEmpty("beagle-test-empty-indi.xml", "");
	lTestIndi->getWrappedValue() = lEmpty.mPath;
	CHECK(ioErrorOf([&] { lEvolver.testIndividual(NULL, *lContext); }).find("contains no individual") != std::string::npos);

	TempFile lFile("beagle-test-indi.xml", writeIndividual(*makeIndividual(*lSystem)));
	lTestIndi->getWrappedValue() = lFile.mPath;
	try {
		lEvolver.testIndividual(NULL, *lContext);
		FAIL("no exception for a missing evaluation operator");
	} catch(Beagle::RunTimeException& inException) {
		CHECK(inException.getMessage().find("no evaluation operator") != std::string::npos);
	}
}


// coreB-13: reading a hall-of-fame restores the context's individual index
// as well as its individual handle.
TEST_CASE("HallOfFame::readWithContext restores the context's individual")
{
	Beagle::System::Handle     lSystem = makeBitStrSystem();
	Beagle::Context::Handle    lContext = makeContext(lSystem);
	Beagle::Individual::Handle lIndividual = makeIndividual(*lSystem);
	const std::string          lText = writeIndividual(*lIndividual);
	Beagle::Individual::Handle lCurrent = makeIndividual(*lSystem);
	lContext->setIndividualHandle(lCurrent);
	lContext->setIndividualIndex(7);
	std::istringstream    lStream("<HallOfFame><Member generation=\"1\" deme=\"0\">" + lText + "</Member><Member>" + lText + "</Member></HallOfFame>");
	Beagle::XML::Document lDocument(lStream);
	Beagle::HallOfFame    lHOF;
	lHOF.readWithContext(lDocument.getFirstDataTag(), *lContext);
	CHECK(lHOF.size() == 2);
	CHECK(lContext->getIndividualHandle() == lCurrent);
	CHECK(lContext->getIndividualIndex() == 7);
}


// R2-2: an <Individual> of an unknown type, or with no type and no Individual
// concept, stops IndividualBag::readIndividuals and History::readWithSystem
// with an IOException naming the type, not a null pointer dereference.
TEST_CASE("IndividualBag and History readers reject an individual of an unknown type")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	{
		std::istringstream    lStream("<Deme><Individual type=\"NoSuchIndividual\"/></Deme>");
		Beagle::XML::Document lDocument(lStream);
		Beagle::IndividualBag lBag;
		const std::string     lMessage = ioErrorOf([&]() {
			lBag.readIndividuals(lDocument.getFirstDataTag()->getFirstChild(), *lContext);
		});
		CHECK(lMessage.find("NoSuchIndividual") != std::string::npos);
	}
	{
		std::istringstream lStream(
			"<History idfirst=\"0\" idcounter=\"0\"><Individual type=\"NoSuchIndividual\"/></History>");
		Beagle::XML::Document   lDocument(lStream);
		Beagle::History::Handle lHistory = new Beagle::History;
		const std::string       lMessage = ioErrorOf([&]() {
			lHistory->readWithSystem(lDocument.getFirstDataTag(), *lSystem);
		});
		CHECK(lMessage.find("NoSuchIndividual") != std::string::npos);
	}
	{
		// No type and no Individual concept in a bare system.
		Beagle::System::Handle  lBare = new Beagle::System;
		Beagle::Context::Handle lBareContext = makeContext(lBare);
		std::istringstream      lStream("<Deme><Individual/></Deme>");
		Beagle::XML::Document   lDocument(lStream);
		Beagle::IndividualBag   lBag;
		const std::string       lMessage = ioErrorOf([&]() {
			lBag.readIndividuals(lDocument.getFirstDataTag()->getFirstChild(), *lBareContext);
		});
		CHECK(lMessage.find("Individual") != std::string::npos);
	}
}


// R2-6 (coreB-15): a comment inside a <Trace> is skipped, not read as an <Entry>.
TEST_CASE("HistoryTrace::read skips comments between entries")
{
	std::istringstream lStream(
		"<Trace deme=\"0\" id=\"3\"><!-- first --><Entry var=\"0\" generation=\"1\"/><!-- end --></Trace>");
	Beagle::XML::Document lDocument(lStream);
	Beagle::HistoryTrace  lTrace;
	CHECK_NOTHROW(lTrace.read(lDocument.getFirstDataTag()));
	CHECK(lTrace.size() == 1);
}


// Phase 10 PR D round 2: a <Deme> with two <Population> children read both,
// and the last one won silently; a vivarium already refused two.
TEST_CASE("Deme::readWithContext refuses a deme with two <Population> elements")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	std::istringstream      lStream(
		"<Vivarium><Population><Deme><Population/><Population/></Deme></Population></Vivarium>");
	Beagle::XML::Document lDocument(lStream);
	Beagle::Vivarium      lVivarium;
	const std::string     lMessage = ioErrorOf([&]() { lVivarium.readWithContext(lDocument.getFirstDataTag(), *lContext); });
	CHECK(lMessage.find("one <Population>") != std::string::npos);
}


// Phase 10 PR D round 2: the generation, population size, item and measure
// values of <Stats> were read with str2uint()/str2dbl(): "-1" became
// 4294967295, "x" and "1.5abc" became 0 and 1.5, silently.
TEST_CASE("Stats::readWithContext refuses malformed numbers")
{
	Beagle::System::Handle  lSystem = makeBitStrSystem();
	Beagle::Context::Handle lContext = makeContext(lSystem);
	const auto              readStats = [&](const std::string& inXML) {
		std::istringstream    lStream(inXML);
		Beagle::XML::Document lDocument(lStream);
		Beagle::Stats         lStats;
		return ioErrorOf([&]() { lStats.readWithContext(lDocument.getFirstDataTag(), *lContext); });
	};
	CHECK(readStats("<Stats generation=\"1\" popsize=\"2\"><Item key=\"a\">0.5</Item><Measure id=\"f\"><Avg>nan</Avg><Max>-inf</Max></Measure></Stats>") == "");
	CHECK(readStats("<Stats generation=\"-1\" popsize=\"2\"/>").find("'-1'") != std::string::npos);
	CHECK(readStats("<Stats generation=\"1\" popsize=\"x\"/>").find("'x'") != std::string::npos);
	CHECK(readStats("<Stats generation=\"1\" popsize=\"2\"><Item key=\"a\">1.5abc</Item></Stats>").find("'1.5abc'") != std::string::npos);
	CHECK(readStats("<Stats generation=\"1\" popsize=\"2\"><Measure id=\"f\"><Avg>abc</Avg></Measure></Stats>").find("'abc'") != std::string::npos);
	CHECK(readStats("<Stats generation=\"1\" popsize=\"2\"><Measure id=\"f\"><Min>1e999</Min></Measure></Stats>").find("'1e999'") != std::string::npos);
}


// Phase 10 PR D round 2: the var and generation attributes of <Entry> and the
// id and var of <Parent> were read with str2uint(): "-1" became 4294967295
// and "x" became 0, silently.
TEST_CASE("HistoryEntry::read refuses malformed numbers")
{
	const auto readEntry = [](const std::string& inXML) {
		std::istringstream    lStream(inXML);
		Beagle::XML::Document lDocument(lStream);
		Beagle::HistoryEntry  lEntry;
		return ioErrorOf([&]() { lEntry.read(lDocument.getFirstDataTag()); });
	};
	CHECK(readEntry("<Entry var=\"1\" generation=\"2\"><Parent id=\"3\" var=\"4\"/></Entry>") == "");
	CHECK(readEntry("<Entry var=\"-1\" generation=\"2\"/>").find("'-1'") != std::string::npos);
	CHECK(readEntry("<Entry var=\"1\" generation=\"x\"/>").find("'x'") != std::string::npos);
	CHECK(readEntry("<Entry var=\"1\" generation=\"2\"><Parent id=\"3z\" var=\"4\"/></Entry>").find("'3z'") != std::string::npos);
	CHECK(readEntry("<Entry var=\"1\" generation=\"2\"><Parent id=\"3\" var=\"1.5\"/></Entry>").find("'1.5'") != std::string::npos);
}
