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

TEST_CASE("QuasiRandom::setState with an empty state sets the dimensionality to 0")
{
	Beagle::Randomizer  lRand(1);
	Beagle::QuasiRandom lQR(3, lRand);
	REQUIRE(lQR.getDimensionality() == 3);
	lQR.setState("");
	CHECK(lQR.getDimensionality() == 0);
	CHECK(lQR.getState() == "");
}

TEST_CASE("QuasiRandom: the counters restart after a base power nears LONG_MAX")
{
	// Dimensionality 1 uses two bases. A base of 2^21 reaches the reset after
	// its second digit (2^42 >= LONG_MAX / 2^21): set the count to 2^21 - 1, so
	// that the next draw resets the counters. The draw after it must then be
	// the first point of the sequence, as from a count of 0.
	const unsigned long lBase = (1UL << 21);
	std::ostringstream  lPrefix;
	lPrefix << "1," << lBase << ',';
	for(unsigned long j = 1; j < lBase; ++j) lPrefix << j << ',';
	lPrefix << "2,1,";
	Beagle::QuasiRandom lAfterReset;
	lAfterReset.setState(lPrefix.str() + std::to_string(lBase - 1));
	Beagle::QuasiRandom lFresh;
	lFresh.setState(lPrefix.str() + "0");

	Eigen::VectorXd lV;
	lAfterReset.getUniformVector(lV); // reaches the reset
	CHECK(lAfterReset.getState().substr(lAfterReset.getState().rfind(',') + 1) == "0");
	Eigen::VectorXd lA, lB;
	lAfterReset.getUniformVector(lA);
	lFresh.getUniformVector(lB);
	REQUIRE(lA.size() == 1);
	REQUIRE(lB.size() == 1);
	CHECK(lA[0] == lB[0]);
}

TEST_CASE("System: a Logger or Randomizer concept naming an alias keeps the component")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::Package);
	lSystem->getFactory().setConcept("Logger", "Beagle::LoggerXML");
	lSystem->getFactory().setConcept("Randomizer", "Beagle::Randomizer");
	const Beagle::Logger*     lLogger = &lSystem->getLogger();
	const Beagle::Randomizer* lRandomizer = &lSystem->getRandomizer();
	lSystem->replaceComponentsByConcepts();
	CHECK(&lSystem->getLogger() == lLogger);
#if !defined(BEAGLE_USE_OMP_NR) && !defined(BEAGLE_USE_OMP_R)
	CHECK(&lSystem->getRandomizer() == lRandomizer);
#else
	(void)lRandomizer;
#endif
}

namespace
{

// Exposes the protected Evolver::readMilestone().
class MilestoneEvolver : public Beagle::Evolver
{
public:
	void readMilestoneForTest(const std::string& inFileName, Beagle::System& ioSystem)
	{
		readMilestone(inFileName, ioSystem);
	}
};

// Writes a text into a file of the build directory and returns its name.
std::string writeFile(const std::string& inName, const std::string& inText)
{
	std::ofstream lFile(inName.c_str());
	lFile << inText;
	return inName;
}

}

TEST_CASE("Evolver::readMilestone refuses a negative or malformed generation or deme")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(8));
	MilestoneEvolver  lEvolver;
	const std::string lNegative = writeFile("core_run_milestone_negative.xml",
	                                        "<?xml version=\"1.0\"?>\n<Beagle version=\"4.0.0\" generation=\"-1\" deme=\"0\"></Beagle>\n");
	CHECK_THROWS_AS(lEvolver.readMilestoneForTest(lNegative, *lSystem), Beagle::IOException);
	const std::string lMalformed = writeFile("core_run_milestone_malformed.xml",
	                                         "<?xml version=\"1.0\"?>\n<Beagle version=\"4.0.0\" generation=\"3\" deme=\"x1\"></Beagle>\n");
	CHECK_THROWS_AS(lEvolver.readMilestoneForTest(lMalformed, *lSystem), Beagle::IOException);
	std::remove(lNegative.c_str());
	std::remove(lMalformed.c_str());
}

namespace
{

// Exposes the protected ReplacementStrategyOp::buildRoulette().
class RouletteStrategy : public Beagle::ReplacementStrategyOp
{
public:
	RouletteStrategy() :
		Beagle::ReplacementStrategyOp("RouletteStrategy")
	{ }
	virtual void operate(Beagle::Deme&, Beagle::Context&)
	{ }
	void buildRouletteForTest(Beagle::RouletteT<unsigned int>& outRoulette, Beagle::Context& ioContext) const
	{
		buildRoulette(outRoulette, ioContext);
	}
};

}

TEST_CASE("ReplacementStrategyOp::buildRoulette without a breeder tree throws in every build")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(8));
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	RouletteStrategy                lStrategy;
	Beagle::RouletteT<unsigned int> lRoulette;
	CHECK_THROWS_AS(lStrategy.buildRouletteForTest(lRoulette, lContext), Beagle::RunTimeException);
}

#ifndef BEAGLE_NDEBUG
TEST_CASE("GP::Primitive::getChildrenNodeIndex on a terminal asserts in Debug builds")
{
	Beagle::GP::TokenT<Beagle::Double> lTerminal("x");
	REQUIRE(lTerminal.getNumberArguments() == 0);
	Beagle::GP::Context lContext;
	CHECK_THROWS_AS(lTerminal.getChildrenNodeIndex(0, lContext), Beagle::AssertException);
}
#endif

#if defined(BEAGLE_USE_OMP_R)
#include <omp.h>

#include <vector>

namespace
{

// A randomizer of a user subclass.
class UserRandomizer : public Beagle::Randomizer
{ };

// Restores the OpenMP thread count when it goes out of scope.
struct OmpThreadsGuard
{
	int mSaved;
	OmpThreadsGuard() :
		mSaved(omp_get_max_threads())
	{ }
	~OmpThreadsGuard() { omp_set_num_threads(mSaved); }
	OmpThreadsGuard(const OmpThreadsGuard&) = delete;
	OmpThreadsGuard& operator=(const OmpThreadsGuard&) = delete;
};

// Initializes ioSystem with inThreads threads and seed 5.
void initWithThreads(Beagle::System& ioSystem, unsigned int inThreads)
{
	omp_set_num_threads(int(inThreads));
	std::vector<std::string> lArgs = {"test_core_run", "-OBlg.console.level=0", "-OBlg.file.name=",
	                                  "-OBec.rand.seed=5", "-OBec.omp.threads=" + std::to_string(inThreads)};
	std::vector<char*>       lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	ioSystem.initialize(int(lArgv.size()), &lArgv[0]);
}

}

TEST_CASE("RandomizerMulti::init refuses a bag of user randomizers of another size")
{
	OmpThreadsGuard                 lGuard;
	Beagle::Randomizer::Bag::Handle lBag = new Beagle::Randomizer::Bag(1);
	(*lBag)[0] = new UserRandomizer;
	Beagle::System::Handle lSystem = new Beagle::System(new Beagle::Factory,
	                                                    new Beagle::LoggerXML,
	                                                    new Beagle::RandomizerMulti(lBag),
	                                                    new Beagle::OpenMP,
	                                                    new Beagle::Register);
	lSystem->addPackage(new Beagle::Package);
	CHECK_THROWS_AS(initWithThreads(*lSystem, 2), Beagle::RunTimeException);
}

TEST_CASE("RandomizerMulti::readWithSystem skips the comments of its element")
{
	OmpThreadsGuard        lGuard;
	Beagle::System::Handle lFirst = new Beagle::System;
	lFirst->addPackage(new Beagle::Package);
	initWithThreads(*lFirst, 2);
	std::string lXML = lFirst->getComponent("RandomizerMulti")->serialize();
	// A comment before each randomizer, as a hand-edited milestone may hold.
	std::string::size_type lPos = 0;
	unsigned int           lInserted = 0;
	while((lPos = lXML.find("<Randomizer ", lPos)) != std::string::npos) {
		lXML.insert(lPos, "<!-- thread -->");
		lPos += std::string("<!-- thread --><Randomizer ").size();
		++lInserted;
	}
	REQUIRE(lInserted == 2);
	CAPTURE(lXML);

	Beagle::System::Handle lSecond = new Beagle::System;
	lSecond->addPackage(new Beagle::Package);
	initWithThreads(*lSecond, 2);
	std::istringstream        lStream(lXML);
	Beagle::XML::Document     lDocument(lStream);
	Beagle::Component::Handle lMulti = lSecond->getComponent("RandomizerMulti");
	REQUIRE_NOTHROW(lMulti->readWithSystem(lDocument.getFirstDataTag(), *lSecond));
	CHECK(lMulti->serialize() == lFirst->getComponent("RandomizerMulti")->serialize());
}

// Phase 10 PR D round 2: readWithSystem() replaced the bag with plain
// Randomizers, so that a restart lost the user's Randomizer subclass.
TEST_CASE("RandomizerMulti::readWithSystem keeps the user's randomizers")
{
	OmpThreadsGuard        lGuard;
	Beagle::System::Handle lFirst = new Beagle::System;
	lFirst->addPackage(new Beagle::Package);
	initWithThreads(*lFirst, 2);
	const std::string lXML = lFirst->getComponent("RandomizerMulti")->serialize();

	Beagle::Randomizer::Bag::Handle lBag = new Beagle::Randomizer::Bag(2);
	(*lBag)[0] = new UserRandomizer;
	(*lBag)[1] = new UserRandomizer;
	Beagle::RandomizerMulti::Handle lMulti = new Beagle::RandomizerMulti(lBag);
	Beagle::System::Handle          lSecond = new Beagle::System(new Beagle::Factory,
	                                                             new Beagle::LoggerXML,
	                                                             lMulti,
	                                                             new Beagle::OpenMP,
	                                                             new Beagle::Register);
	lSecond->addPackage(new Beagle::Package);
	initWithThreads(*lSecond, 2);
	std::istringstream    lStream(lXML);
	Beagle::XML::Document lDocument(lStream);
	lMulti->readWithSystem(lDocument.getFirstDataTag(), *lSecond);
	for(unsigned int i = 0; i < 2; ++i) {
		CAPTURE(i);
		CHECK(dynamic_cast<UserRandomizer*>((*lMulti)[i].getPointer()) != nullptr);
	}
	CHECK(lMulti->serialize() == lXML);
}
#endif
