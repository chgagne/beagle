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

// EC operators checked on their own: RegisterReadOp reading a register file
// during a run, and EvaluationMultipleOp padding a group from a deme.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{

// An EvaluationMultipleOp that is never asked to evaluate; it exposes enlargeGroup.
class GroupOp : public Beagle::EC::EvaluationMultipleOp
{
public:
	explicit GroupOp(unsigned int inIndisPerGroup) :
		Beagle::EC::EvaluationMultipleOp(inIndisPerGroup)
	{ }
	void combineFitnesses(Beagle::Fitness::Handle, const Beagle::Fitness::Handle) const override
	{ }
	Beagle::Fitness::Bag::Handle evaluateCase(Beagle::Individual::Bag&, Beagle::Context::Bag&) override
	{
		return NULL;
	}
	unsigned int enlarge(Beagle::Individual::Bag& ioIndividuals, Beagle::Context::Bag& ioContexts)
	{
		return enlargeGroup(ioIndividuals, ioContexts);
	}
};

}

TEST_CASE("RegisterReadOp reads the register of its file at the reading interval")
{
	const std::filesystem::path lFile = std::filesystem::temp_directory_path() / "beagle_test_register_read.conf";
	{
		std::ofstream lStream(lFile);
		lStream << "<?xml version=\"1.0\"?>\n<Beagle>\n  <System>\n    <Register>\n";
		lStream << "      <Entry key=\"ec.conf.readinterval\">3</Entry>\n";
		lStream << "    </Register>\n  </System>\n</Beagle>\n";
	}

	Beagle::System::Handle     lSystem = new Beagle::System;
	Beagle::EC::RegisterReadOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::UInt::Handle lInterval = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.conf.readinterval"]);
	lInterval->getWrappedValue() = 1;
	Beagle::String::Handle lFileName = Beagle::castHandleT<Beagle::String>(lSystem->getRegister()["ec.conf.reread.file"]);
	lFileName->getWrappedValue() = lFile.string();

	Beagle::Deme    lDeme;
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeIndex(0);
	lContext.setGeneration(1);
	lOp.operate(lDeme, lContext);
	Beagle::UInt::Handle lRead = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.conf.readinterval"]);
	CHECK(lRead->getWrappedValue() == 3);

	std::filesystem::remove(lFile);
}

namespace
{

// Initialize a system holding the RegisterReadOp parameters with the given
// -OB arguments, console and file logging off; returns ec.conf.reread.file.
std::string rereadFileAfter(const std::vector<std::string>& inArgs)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::Package);
	lSystem->addPackage(new Beagle::EC::Package);
	Beagle::EC::RegisterReadOp lOp;
	lOp.registerParams(*lSystem);
	std::vector<std::string> lStore = {"test_ec_operators", "-OBlg.console.level=0", "-OBlg.file.name="};
	lStore.insert(lStore.end(), inArgs.begin(), inArgs.end());
	std::vector<char*> lArgv;
	for(std::string& lArg : lStore) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);
	lSystem->initialize((int)lStore.size(), lArgv.data());
	return Beagle::castHandleT<Beagle::String>(lSystem->getRegister()["ec.conf.reread.file"])->getWrappedValue();
}

} // namespace

TEST_CASE("RegisterReadOp takes its file from ec.conf.reread.file, and ec.conf.file in a file")
{
	// Its key was ec.conf.file, which the command line reads as an alias of
	// conf, so the file could not be given there (ledger ec-06).
	CHECK(rereadFileAfter({"-OBec.conf.reread.file=reread.conf"}) == "reread.conf");

	const std::filesystem::path lFile = std::filesystem::temp_directory_path() / "beagle_test_register_legacy.conf";
	{
		std::ofstream lStream(lFile);
		lStream << "<?xml version=\"1.0\"?>\n<Beagle>\n  <System>\n    <Register>\n";
		lStream << "      <Entry key=\"ec.conf.file\">legacy.conf</Entry>\n";
		lStream << "    </Register>\n  </System>\n</Beagle>\n";
	}
	CHECK(rereadFileAfter({"-OBregister=" + lFile.string()}) == "legacy.conf");
	std::filesystem::remove(lFile);
}

TEST_CASE("EvaluationMultipleOp cannot pad a group from a deme with no other individual")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	lDeme->push_back(new Beagle::Individual);
	lDeme->push_back(new Beagle::Individual);
	Beagle::Context::Handle lContext = new Beagle::Context;
	lContext->setSystemHandle(lSystem);
	lContext->setDemeHandle(lDeme);

	// The group already holds every individual of the deme and needs one more.
	Beagle::Individual::Bag lIndividuals;
	Beagle::Context::Bag    lContexts;
	for(unsigned int i = 0; i < lDeme->size(); ++i) {
		lIndividuals.push_back((*lDeme)[i]);
		lContexts.push_back(lContext);
	}
	GroupOp lOp(3);
	CHECK_THROWS_AS(lOp.enlarge(lIndividuals, lContexts), Beagle::RunTimeException);
}

TEST_CASE("EvaluationMultipleOp pads a group without drawing the same individual twice")
{
	// The padding drew with replacement from the individuals not in the group
	// (ledger R2-5).
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < 3; ++i)
		lDeme->push_back(new Beagle::Individual);
	Beagle::Context::Handle lContext = new Beagle::Context;
	lContext->setSystemHandle(lSystem);
	lContext->setDemeHandle(lDeme);

	GroupOp lOp(3);
	for(unsigned int lRun = 0; lRun < 20; ++lRun) {
		// The group holds the first individual and needs the two others.
		Beagle::Individual::Bag lIndividuals;
		Beagle::Context::Bag    lContexts;
		lIndividuals.push_back((*lDeme)[0]);
		lContexts.push_back(lContext);
		CHECK(lOp.enlarge(lIndividuals, lContexts) == 2);
		REQUIRE(lIndividuals.size() == 3);
		CHECK(lIndividuals[1] != lIndividuals[2]);
		CHECK(lIndividuals[1] != (*lDeme)[0]);
		CHECK(lIndividuals[2] != (*lDeme)[0]);
	}
}

TEST_CASE("StatsCalcFitnessSimpleOp gives a zero deviation, not nan, for equal fitnesses")
{
	// The one-pass variance of three fitnesses equal to 0.1 is about -1.7e-18,
	// and its square root was nan (ledger ec-09).
	Beagle::Deme lDeme;
	for(unsigned int i = 0; i < 3; ++i) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EC::FitnessSimple(0.1));
		lDeme.push_back(lIndividual);
	}
	Beagle::Context                      lContext;
	Beagle::Stats                        lStats;
	Beagle::EC::StatsCalcFitnessSimpleOp lOp;
	lOp.calculateStatsDeme(lStats, lDeme, lContext);
	REQUIRE(lStats.size() == 1);
	CHECK(lStats[0].mStd == 0.0);
}

TEST_CASE("StatsCalculateOp gives a zero vivarium deviation, not nan, for equal deme averages")
{
	// Three demes of two individuals, all with the fitness below: the one-pass
	// variance of the vivarium is about -1.4e-14 (ledger ec-09).
	const double     lValue = 3.7052266664574676;
	Beagle::Vivarium lVivarium;
	for(unsigned int i = 0; i < 3; ++i) {
		Beagle::Deme::Handle  lDeme = new Beagle::Deme;
		Beagle::Stats::Handle lStats = new Beagle::Stats("", 0, 2, true);
		lStats->push_back(Beagle::Measure("fitness", lValue, 0.0, lValue, lValue));
		lDeme->addMember(lStats);
		lVivarium.push_back(lDeme);
	}
	Beagle::Context                      lContext;
	Beagle::Stats                        lStats;
	Beagle::EC::StatsCalcFitnessSimpleOp lOp;
	lOp.calculateStatsVivarium(lStats, lVivarium, lContext);
	REQUIRE(lStats.size() == 1);
	CHECK(lStats[0].mStd == 0.0);
}

TEST_CASE("The description of ec.hfc.size says that it is unused")
{
	// HFC moves every individual above the threshold whatever ec.hfc.size
	// (ledger ec-11); the key stays registered so that old files still load.
	Beagle::System::Handle                    lSystem = new Beagle::System;
	Beagle::EC::HierarchicalFairCompetitionOp lOp;
	lOp.registerParams(*lSystem);
	const Beagle::Register::Description& lDescription = lSystem->getRegister().getDescription("ec.hfc.size");
	CHECK(lDescription.mBrief.find("(unused)") != std::string::npos);
	CHECK(lDescription.mDescription.find("Unused (deprecated)") == 0);
}

TEST_CASE("An invalid parameter stops with a ValidationException in every build")
{
	// Beagle_ValidateParameterM was compiled only without BEAGLE_NDEBUG, so a
	// Release build ran on with ec.sel.tournsize=0 (Phase 10 ruling 4j).
	Beagle::System::Handle         lSystem = new Beagle::System;
	Beagle::EC::SelectTournamentOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::UInt::Handle lSize = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.sel.tournsize"]);
	lSize->getWrappedValue() = 0;
	Beagle::Individual::Bag lPool;
	lPool.push_back(new Beagle::Individual);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	std::string lMessage;
	try {
		lOp.selectOneIndividual(lPool, lContext);
	} catch(Beagle::ValidationException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage == "The parameter ec.sel.tournsize is invalid (>0).");
}
