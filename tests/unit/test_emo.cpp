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

// Multi-objective EA (Open BEAGLE 4.0, Phase 10): NSGA2Op stops with a clear
// message when the deme cannot fill the requested population, and
// ParetoFrontHOF::updateWithDeme returns whether the front changed.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/EMO.hpp"

#include <cfloat>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{

// A deme of individuals with the given two-objective fitnesses.
Beagle::Deme::Handle makeDeme(const std::vector<std::vector<double>>& inFitnesses)
{
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(const std::vector<double>& lFitness : inFitnesses) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EMO::FitnessMultiObj(lFitness));
		lDeme->push_back(lIndividual);
	}
	return lDeme;
}

std::string messageOf(Beagle::EMO::NSGA2Op& ioOp, Beagle::Deme& ioDeme, Beagle::Context& ioContext)
{
	try {
		ioOp.operate(ioDeme, ioContext);
	} catch(Beagle::Exception& inException) {
		return inException.getMessage();
	}
	return "";
}

// Exposes NSGA2Op's crowding distance.
class CrowdingNSGA2Op : public Beagle::EMO::NSGA2Op
{
public:
	using Beagle::EMO::NSGA2Op::Distances;
	using Beagle::EMO::NSGA2Op::evalCrowdingDistance;
};

// Crowding distance of each individual of the pool, by pool index.
std::vector<double> crowdingDistances(const Beagle::Deme& inDeme)
{
	CrowdingNSGA2Op            lOp;
	Beagle::Individual::Bag    lPool(inDeme);
	CrowdingNSGA2Op::Distances lDistances;
	lOp.evalCrowdingDistance(lDistances, lPool);
	std::vector<double> lByIndex(lPool.size(), -1.0);
	for(const auto& lDistance : lDistances) lByIndex[lDistance.second] = lDistance.first;
	return lByIndex;
}

} // namespace

TEST_CASE("NSGA2Op as a standard operator needs a deme at least as large as the population size, and a size above 0")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::EMO::NSGA2Op   lOp;
	lOp.registerParams(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeIndex(0);
	Beagle::Object::Handle lEntry = lSystem->getRegister()["ec.pop.size"];
	Beagle::UIntArray&     lPopSize = *Beagle::castHandleT<Beagle::UIntArray>(lEntry);

	// Population size 2 from a deme of 4: the first front, then by crowding.
	lPopSize = Beagle::UIntArray(1, 2);
	Beagle::Deme::Handle lDeme = makeDeme({{1.0, 4.0}, {4.0, 1.0}, {0.0, 0.0}, {2.0, 2.0}});
	lContext.setDemeHandle(lDeme);
	CHECK(messageOf(lOp, *lDeme, lContext).empty());
	CHECK(lDeme->size() == 2);

	// Population size 5 from a deme of 3.
	lPopSize = Beagle::UIntArray(1, 5);
	lDeme = makeDeme({{1.0, 4.0}, {4.0, 1.0}, {0.0, 0.0}});
	lContext.setDemeHandle(lDeme);
	std::string lMessage = messageOf(lOp, *lDeme, lContext);
	CHECK(lMessage.find("NSGA2") != std::string::npos);
	CHECK(lMessage.find("ec.pop.size") != std::string::npos);

	// Population size 0.
	lPopSize = Beagle::UIntArray(1, 0);
	lDeme = makeDeme({{1.0, 4.0}, {4.0, 1.0}, {0.0, 0.0}});
	lContext.setDemeHandle(lDeme);
	lMessage = messageOf(lOp, *lDeme, lContext);
	CHECK(lMessage.find("ec.pop.size") != std::string::npos);
}

TEST_CASE("NSGA2Op as a standard operator stops with a message when ec.pop.size has no entry for the deme")
{
	// The deme index was used in ec.pop.size without a bounds check (ledger R2-4).
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::EMO::NSGA2Op   lOp;
	lOp.registerParams(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeIndex(1);
	Beagle::Object::Handle lEntry = lSystem->getRegister()["ec.pop.size"];
	Beagle::UIntArray&     lPopSize = *Beagle::castHandleT<Beagle::UIntArray>(lEntry);
	lPopSize = Beagle::UIntArray(1, 2);
	Beagle::Deme::Handle lDeme = makeDeme({{1.0, 4.0}, {4.0, 1.0}, {0.0, 0.0}, {2.0, 2.0}});
	lContext.setDemeHandle(lDeme);
	const std::string lMessage = messageOf(lOp, *lDeme, lContext);
	CHECK(lMessage.find("no 'ec.pop.size' entry") != std::string::npos);
	CHECK(lDeme->size() == 4);
}

TEST_CASE("ParetoFrontHOF::updateWithDeme returns true when the front changed, false when not")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::EMO::ParetoFrontHOF lFront;

	Beagle::Deme::Handle lDeme = makeDeme({{1.0, 4.0}, {4.0, 1.0}, {0.0, 0.0}});
	lContext.setDemeHandle(lDeme);
	CHECK(lFront.updateWithDeme(1, *lDeme, lContext));
	CHECK(lFront.size() == 2);
	// The same deme again: nothing added, nothing removed.
	CHECK_FALSE(lFront.updateWithDeme(1, *lDeme, lContext));
	// A dominating individual replaces both.
	Beagle::Deme::Handle lBetter = makeDeme({{5.0, 5.0}});
	CHECK(lFront.updateWithDeme(1, *lBetter, lContext));
	CHECK(lFront.size() == 1);
}

TEST_CASE("NPGA2Op never selects a dominated participant when a participant that dominates it is in the tournament")
{
	// es-emo-05: erasing from the non-dominated list while walking it forward
	// skipped the next element, so in a tournament drawn as A, B, C with C
	// dominating both A and B, B stayed in the list and could win on niche count.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
	Beagle::EMO::NPGA2Op lOp;
	lOp.registerParams(*lSystem);
	Beagle::Object::Handle lTournSize = lSystem->getRegister()["ec.npga2.tournsize"];
	Beagle::castHandleT<Beagle::UInt>(lTournSize)->getWrappedValue() = 3;
	Beagle::Object::Handle lNicheRadius = lSystem->getRegister()["ec.npga2.nicheradius"];
	Beagle::castHandleT<Beagle::Float>(lNicheRadius)->getWrappedValue() = 10.0f;
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeIndex(0);

	// Types 0 and 1 do not dominate each other; type 2 dominates both.
	const std::vector<std::vector<double>> lTypes = {{1.0, 0.0}, {0.0, 1.0}, {2.0, 2.0}};
	std::vector<std::vector<double>>       lFitnesses;
	for(unsigned int i = 0; i < 30; ++i) lFitnesses.push_back(lTypes[i % 3]);
	Beagle::Deme::Handle lDeme = makeDeme(lFitnesses);
	lContext.setDemeHandle(lDeme);

	// Replay the participant draws with a copy of the randomizer.
	lSystem->getRandomizer().seed(7);
	Beagle::Randomizer lReplay;
	lReplay.setState(lSystem->getRandomizer().getState());
	lOp.operate(*lDeme, lContext);
	REQUIRE(lDeme->size() == 30);
	unsigned int lTournamentsWithDominant = 0;
	for(unsigned int i = 0; i < 30; ++i) {
		bool lDominantDrawn = false;
		for(unsigned int j = 0; j < 3; ++j) {
			if((lReplay.rollInteger(0, 29) % 3) == 2) lDominantDrawn = true;
		}
		if(!lDominantDrawn) continue;
		++lTournamentsWithDominant;
		CAPTURE(i);
		const Beagle::EMO::FitnessMultiObj& lWinner =
			Beagle::castObjectT<const Beagle::EMO::FitnessMultiObj&>(*(*lDeme)[i]->getFitness());
		CHECK(lWinner[0] == 2.0);
		CHECK(lWinner[1] == 2.0);
	}
	CHECK(lTournamentsWithDominant > 0);
}

TEST_CASE("NSGA-II crowding distance divides each objective's contribution by its range on the front")
{
	// es-emo-06: the raw objective differences were summed, so the objective
	// with the largest scale dominated the distance. Deb et al. (2002) divide
	// each objective's difference by its range (f_max - f_min) on the front.
	Beagle::Deme::Handle      lDeme = makeDeme({{0.0, 1000.0}, {1.0, 600.0}, {5.0, 590.0}, {9.0, 580.0}, {10.0, 0.0}});
	const std::vector<double> lDistances = crowdingDistances(*lDeme);
	REQUIRE(lDistances.size() == 5);
	CHECK(lDistances[0] == DBL_MAX);
	CHECK(lDistances[4] == DBL_MAX);
	CHECK(lDistances[1] == doctest::Approx((5.0 / 10.0) + (410.0 / 1000.0)));
	CHECK(lDistances[2] == doctest::Approx((8.0 / 10.0) + (20.0 / 1000.0)));
	CHECK(lDistances[3] == doctest::Approx((5.0 / 10.0) + (590.0 / 1000.0)));

	// An objective with the same value everywhere (zero range) contributes
	// nothing, not 0/0. Its sort leaves ties in any order, so the two boundary
	// individuals of that objective can be any two: check only the others.
	lDeme = makeDeme({{0.0, 5.0}, {1.0, 5.0}, {3.0, 5.0}, {4.0, 5.0}});
	const std::vector<double> lFlat = crowdingDistances(*lDeme);
	REQUIRE(lFlat.size() == 4);
	for(unsigned int i = 0; i < 4; ++i) {
		CAPTURE(i);
		CHECK_FALSE(std::isnan(lFlat[i]));
		if((i == 1 || i == 2) && (lFlat[i] < DBL_MAX)) CHECK(lFlat[i] == doctest::Approx(3.0 / 4.0));
	}
}

TEST_CASE("The EMO package's SelectionOp concept is a selection operator (SelectTournamentOp)")
{
	// es-emo-11: the concept named NPGA2Op, which is not a SelectionOp, so an
	// algorithm that builds its selection from the concept (AlgoSequential,
	// AlgoGenerational, AlgoSteadyState) got an operator of the wrong class.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
	const Beagle::Factory& lFactory = lSystem->getFactory();
	CHECK(lFactory.getConceptTypeName("SelectionOp") == "SelectTournamentOp");
	Beagle::Object::Handle lSelection = lFactory.getConceptAllocator("SelectionOp")->allocate();
	CHECK(dynamic_cast<Beagle::EC::SelectionOp*>(lSelection.getPointer()) != nullptr);
}


TEST_CASE("StatsCalcFitnessMultiObjOp gives a zero deviation, not nan, for equal objectives")
{
	// The one-pass variance of three objectives equal to 0.1 is about -1.7e-18,
	// and its square root was nan (ledger ec-09).
	Beagle::Deme::Handle                    lDeme = makeDeme({{0.1, 0.2}, {0.1, 0.2}, {0.1, 0.2}});
	Beagle::Context                         lContext;
	Beagle::Stats                           lStats;
	Beagle::EMO::StatsCalcFitnessMultiObjOp lOp;
	lOp.calculateStatsDeme(lStats, *lDeme, lContext);
	REQUIRE(lStats.size() == 2);
	CHECK(lStats[0].mStd == 0.0);
	CHECK(lStats[1].mStd == 0.0);
}

TEST_CASE("FitnessMultiObjMin::Bag holds FitnessMultiObjMin handles")
{
	// [EMO-1] The Bag typedef used FitnessMultiObj as its element type, so its
	// elements came back as FitnessMultiObj handles.
	using Bag = Beagle::EMO::FitnessMultiObjMin::Bag;
	CHECK(std::is_same<std::decay_t<decltype(std::declval<Bag&>()[0])>, Beagle::EMO::FitnessMultiObjMin::Handle>::value);
	Bag lBag;
	lBag.push_back(new Beagle::EMO::FitnessMultiObjMin(2, 1.0));
	CHECK(lBag[0]->size() == 2);
}

namespace
{

// Console output of NSGA2Op::init() and NPGA2Op::init() in a system with the
// EMO package, ec.hof.vivasize = 1 and the HallOfFame concept inHOFConcept.
std::string hofInitLog(const std::string& inHOFConcept)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
	lSystem->getFactory().setConcept("HallOfFame", inHOFConcept);
	Beagle::EMO::NSGA2Op lNSGA2;
	Beagle::EMO::NPGA2Op lNPGA2;
	lSystem->registerComponentParams();
	lNSGA2.registerParams(*lSystem);
	lNPGA2.registerParams(*lSystem);
	Beagle::Register& lRegister = lSystem->getRegister();
	lRegister.insertEntry("ec.hof.vivasize", new Beagle::UInt(1), Beagle::Register::Description());
	Beagle::Object::Handle lFile = lRegister["lg.file.name"];
	Beagle::castHandleT<Beagle::String>(lFile)->setWrappedValue("");
	Beagle::Object::Handle lLevel = lRegister["lg.console.level"];
	Beagle::castHandleT<Beagle::UInt>(lLevel)->setWrappedValue(Beagle::Logger::eInfo);
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		lSystem->initComponents();
		lNSGA2.init(*lSystem);
		lNPGA2.init(*lSystem);
		lSystem->getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	return lCapture.str();
}

// Number of occurrences of inWord in inText.
unsigned int countOf(const std::string& inText, const std::string& inWord)
{
	unsigned int lCount = 0;
	for(std::string::size_type lPos = inText.find(inWord); lPos != std::string::npos; lPos = inText.find(inWord, lPos + 1)) ++lCount;
	return lCount;
}

} // namespace

TEST_CASE("NSGA2Op and NPGA2Op warn about a hall-of-fame only when it is not a Pareto front")
{
	// [Ruling B9] Both operators warned that a hall-of-fame is not meaningful in
	// a multiobjective EA even with ParetoFrontHOF, the EMO package's default,
	// which holds the Pareto front; the warning filled the knapsack logs.
	CHECK(countOf(hofInitLog("ParetoFrontHOF"), "hall-of-fame size") == 0);
	CHECK(countOf(hofInitLog("HallOfFame"), "hall-of-fame size") == 2);
}
