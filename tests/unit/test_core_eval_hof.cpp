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

// Evaluation counters and hall-of-fame updates (Phase 10 rulings 2a and 2k).

#include "doctest.h"

#include "Beagle/BitStr.hpp"
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{

// An evaluation operator that gives every individual the fitness 0.
class ZeroEvalOp : public Beagle::EvaluationOp
{
public:
	typedef Beagle::AllocatorT<ZeroEvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	ZeroEvalOp() :
		Beagle::EvaluationOp("ZeroEvalOp")
	{ }
	Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context&) override
	{
		return new Beagle::EC::FitnessSimple(0.0);
	}
};

// An initialized BitStr system that logs nothing.
Beagle::System::Handle makeSystem()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::Package);
	lSystem->addPackage(new Beagle::EC::Package);
	lSystem->addPackage(new Beagle::BitStr::Package(8));
	lSystem->setEvaluationOp("ZeroEvalOp", new ZeroEvalOp::Alloc);
	std::vector<std::string> lStore = {"test_core_eval_hof", "-OBlg.console.level=0", "-OBlg.file.name="};
	std::vector<char*>       lArgv;
	for(std::string& lArg : lStore) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	lSystem->initialize((int)lStore.size(), lArgv.data());
	std::cout.rdbuf(lOldBuf);
	return lSystem;
}

Beagle::Deme::Handle makeDeme(unsigned int inSize)
{
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < inSize; ++i) lDeme->push_back(new Beagle::Individual);
	return lDeme;
}

// Valid statistics, as StatsCalculateOp leaves them at the end of a generation.
Beagle::Stats::Handle validStats(unsigned int inTotalProcessed)
{
	Beagle::Stats::Handle lStats = new Beagle::Stats("", 0, 10, true);
	lStats->addItem("processed", inTotalProcessed);
	lStats->addItem("total-processed", inTotalProcessed);
	return lStats;
}

void setUInt(Beagle::System& ioSystem, const std::string& inKey, unsigned int inValue)
{
	Beagle::UInt::Handle lEntry = Beagle::castHandleT<Beagle::UInt>(ioSystem.getRegister()[inKey]);
	lEntry->getWrappedValue() = inValue;
}

} // namespace

TEST_CASE("Two evaluation operators in one generation count every evaluation")
{
	// The second operator found the statistics already invalid and reset the
	// counters to zero, so it counted only its own evaluations (ledger coreB-01).
	Beagle::System::Handle lSystem = makeSystem();
	ZeroEvalOp             lEval1, lEval2;
	lEval1.registerParams(*lSystem);
	lEval2.registerParams(*lSystem);
	Beagle::EC::TermMaxEvalsOp lTerm;
	lTerm.registerParams(*lSystem);
	setUInt(*lSystem, "ec.term.maxevals", 25);
	setUInt(*lSystem, "ec.hof.vivasize", 0);

	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	Beagle::Deme::Handle     lDeme = makeDeme(10);
	lVivarium->push_back(lDeme);
	lDeme->addMember(validStats(10));
	lVivarium->addMember(validStats(10));

	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setVivariumHandle(lVivarium);
	lContext.setDemeHandle(lDeme);
	lContext.setDemeIndex(0);
	lContext.setGeneration(1);

	lEval1.operate(*lDeme, lContext);
	CHECK(lContext.getProcessedDeme() == 10);
	CHECK(lContext.getTotalProcessedVivarium() == 20);
	CHECK_FALSE(lTerm.terminate(*lDeme, lContext));

	for(unsigned int i = 0; i < 5; ++i) (*lDeme)[i]->getFitness()->setInvalid();
	lEval2.operate(*lDeme, lContext);
	CHECK(lContext.getProcessedDeme() == 15);
	CHECK(lContext.getTotalProcessedDeme() == 25);
	CHECK(lContext.getProcessedVivarium() == 15);
	CHECK(lContext.getTotalProcessedVivarium() == 25);
	CHECK(lTerm.terminate(*lDeme, lContext));
}

TEST_CASE("The first evaluation of a new deme starts its counters from zero")
{
	// Generation 0: the second deme has no statistics yet, so the counts of
	// the first deme must not carry over to it.
	Beagle::System::Handle lSystem = makeSystem();
	ZeroEvalOp             lEval;
	lEval.registerParams(*lSystem);
	setUInt(*lSystem, "ec.hof.vivasize", 0);

	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(makeDeme(10));
	lVivarium->push_back(makeDeme(4));

	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setVivariumHandle(lVivarium);
	lContext.setGeneration(0);
	for(unsigned int d = 0; d < 2; ++d) {
		lContext.setDemeHandle((*lVivarium)[d]);
		lContext.setDemeIndex(d);
		lEval.operate(*(*lVivarium)[d], lContext);
	}
	CHECK(lContext.getProcessedDeme() == 4);
	CHECK(lContext.getTotalProcessedDeme() == 4);
	CHECK(lContext.getProcessedVivarium() == 14);
	CHECK(lContext.getTotalProcessedVivarium() == 14);
}

TEST_CASE("Invalid statistics older than the previous generation start a new count")
{
	// A restart from a milestone written within a generation leaves the
	// vivarium statistics of an older generation invalid: the count of the
	// generation starts at zero, the total goes on.
	Beagle::System::Handle lSystem = makeSystem();
	ZeroEvalOp             lEval;
	lEval.registerParams(*lSystem);
	setUInt(*lSystem, "ec.hof.vivasize", 0);

	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	Beagle::Deme::Handle     lDeme = makeDeme(10);
	lVivarium->push_back(lDeme);
	Beagle::Stats::Handle lDemeStats = validStats(10);
	lDemeStats->setInvalid();
	lDeme->addMember(lDemeStats);
	Beagle::Stats::Handle lVivaStats = validStats(10);
	lVivaStats->setInvalid();
	lVivarium->addMember(lVivaStats);

	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setVivariumHandle(lVivarium);
	lContext.setDemeHandle(lDeme);
	lContext.setDemeIndex(0);
	lContext.setGeneration(3);
	lContext.setProcessedVivarium(7);
	lContext.setTotalProcessedVivarium(30);
	lContext.setProcessedDeme(7);
	lContext.setTotalProcessedDeme(30);

	lEval.operate(*lDeme, lContext);
	CHECK(lContext.getProcessedDeme() == 10);
	CHECK(lContext.getTotalProcessedDeme() == 40);
	CHECK(lContext.getProcessedVivarium() == 10);
	CHECK(lContext.getTotalProcessedVivarium() == 40);
}

TEST_CASE("A hall-of-fame that is not full accepts a worse individual")
{
	// Only individuals better than the worst entry were accepted, so the
	// hall-of-fame could stay below its size (ledger coreB-06).
	Beagle::System::Handle lSystem = makeSystem();
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::HallOfFame lHoF;
	for(double lFitness : {5.0, 3.0, 1.0}) {
		Beagle::Individual lIndividual;
		lIndividual.setFitness(new Beagle::EC::FitnessSimple(lFitness));
		CHECK(lHoF.updateWithIndividual(3, lIndividual, lContext));
	}
	REQUIRE(lHoF.size() == 3);
	// Full: a worse individual is refused, a better one replaces the worst.
	Beagle::Individual lWorse;
	lWorse.setFitness(new Beagle::EC::FitnessSimple(0.5));
	CHECK_FALSE(lHoF.updateWithIndividual(3, lWorse, lContext));
	Beagle::Individual lBetter;
	lBetter.setFitness(new Beagle::EC::FitnessSimple(4.0));
	CHECK(lHoF.updateWithIndividual(3, lBetter, lContext));
	REQUIRE(lHoF.size() == 3);
	lHoF.sort();
	CHECK(Beagle::castHandleT<Beagle::EC::FitnessSimple>(lHoF[0].mIndividual->getFitness())->getValue() == 5.0);
	CHECK(Beagle::castHandleT<Beagle::EC::FitnessSimple>(lHoF[2].mIndividual->getFitness())->getValue() == 3.0);
}

#if !defined(BEAGLE_HAVE_OPENMP)
namespace
{

// A group evaluation: evaluating individual i also gives individual i+1 a valid
// fitness, as a pairwise evaluator may do. Counts its calls.
class PairEvalOp : public Beagle::EvaluationOp
{
public:
	PairEvalOp() :
		Beagle::EvaluationOp("PairEvalOp")
	{ }
	Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context& ioContext) override
	{
		++mCalls;
		const unsigned int lNext = ioContext.getIndividualIndex() + 1;
		Beagle::Deme&      lDeme = ioContext.getDeme();
		if(lNext < lDeme.size()) {
			Beagle::Fitness::Handle lFitness = new Beagle::EC::FitnessSimple(1.0);
			lFitness->setValid();
			lDeme[lNext]->setFitness(lFitness);
		}
		return new Beagle::EC::FitnessSimple(0.0);
	}
	unsigned int mCalls = 0;
};

} // namespace

TEST_CASE("Without OpenMP, operate() skips an individual that an earlier evaluation made valid (as in 4.0.0)")
{
	Beagle::System::Handle lSystem = makeSystem();
	PairEvalOp             lEval;
	lEval.registerParams(*lSystem);
	setUInt(*lSystem, "ec.hof.vivasize", 0);
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	Beagle::Deme::Handle     lDeme = makeDeme(10);
	lVivarium->push_back(lDeme);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setVivariumHandle(lVivarium);
	lContext.setDemeHandle(lDeme);
	lContext.setDemeIndex(0);
	lContext.setGeneration(0);
	lEval.operate(*lDeme, lContext);
	CHECK(lEval.mCalls == 5);
	CHECK(lContext.getProcessedDeme() == 5);
}
#endif
