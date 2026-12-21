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
#include "Beagle/BitStr.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iostream>
#include <random>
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

namespace
{

// Exposes NSGA2Op's sort and crowding distance (Open BEAGLE 4.1.0, W1 task 5).
class SortNSGA2Op : public Beagle::EMO::NSGA2Op
{
public:
	using Beagle::EMO::NSGA2Op::Distances;
	using Beagle::EMO::NSGA2Op::evalCrowdingDistance;
	using Beagle::EMO::NSGA2Op::Fronts;
	using Beagle::EMO::NSGA2Op::sortFastND;
};

// Copy of the sortFastND() of Open BEAGLE 4.0.0 (virtual isDominated() on
// every pair, one list per individual), the reference for the 4.1.0 version.
// One addition: when a front comes out empty while individuals are left (a
// dominance cycle, possible with NaN objectives), 4.0.0 looped forever; like
// 4.1.0, the copy then puts the individuals left in a last front.
SortNSGA2Op::Fronts referenceSortFastND(unsigned int inSortStop, const Beagle::Individual::Bag& inPool)
{
	SortNSGA2Op::Fronts lFronts;
	if(inSortStop == 0) return lFronts;
	lFronts.resize(1);
	unsigned int              lSorted = 0;
	std::vector<unsigned int> lN(inPool.size(), 0);
	SortNSGA2Op::Fronts       lS(inPool.size());
	for(unsigned int i = 0; i < inPool.size(); ++i) {
		Beagle::Fitness::Handle lFitI = inPool[i]->getFitness();
		for(unsigned int j = (i + 1); j < inPool.size(); ++j) {
			Beagle::Fitness::Handle lFitJ = inPool[j]->getFitness();
			if(lFitJ->isDominated(*lFitI)) {
				lS[i].push_back(j);
				++lN[j];
			} else if(lFitI->isDominated(*lFitJ)) {
				lS[j].push_back(i);
				++lN[i];
			}
		}
		if(lN[i] == 0) {
			lFronts.back().push_back(i);
			++lSorted;
		}
	}
	auto lTakeCycles = [&]() {
		if(lFronts.back().empty() && (lSorted < inPool.size())) {
			for(unsigned int i = 0; i < inPool.size(); ++i) {
				if(lN[i] != 0) lFronts.back().push_back(i);
			}
			lSorted = inPool.size();
		}
	};
	lTakeCycles();
	while((lSorted < inPool.size()) && (lSorted < inSortStop)) {
		unsigned int lLast = lFronts.size() - 1;
		lFronts.resize(lFronts.size() + 1);
		for(unsigned int k = 0; k < lFronts[lLast].size(); ++k) {
			unsigned int lPk = lFronts[lLast][k];
			for(unsigned int l = 0; l < lS[lPk].size(); ++l) {
				if(--lN[lS[lPk][l]] == 0) {
					lFronts.back().push_back(lS[lPk][l]);
					++lSorted;
				}
			}
		}
		lTakeCycles();
	}
	return lFronts;
}

// A fitness that maximizes its first objective and minimizes the others: a
// user subclass of FitnessMultiObj, which the fast path must not take.
class MixedFitness : public Beagle::EMO::FitnessMultiObj
{
public:
	explicit MixedFitness(const std::vector<double>& inValues) :
		Beagle::EMO::FitnessMultiObj(inValues)
	{ }
	virtual bool isDominated(const Beagle::Fitness& inRight) const
	{
		const MixedFitness& lRight = Beagle::castObjectT<const MixedFitness&>(inRight);
		bool                lNotEqual = false;
		for(unsigned int i = 0; i < size(); ++i) {
			const double lMine = (i == 0) ? (*this)[i] : -(*this)[i];
			const double lTheirs = (i == 0) ? lRight[i] : -lRight[i];
			if(lMine > lTheirs) return false;
			if(lMine < lTheirs) lNotEqual = true;
		}
		return lNotEqual;
	}
};

enum FitnessKind
{
	eMax,
	eMin,
	eMixed
};

// A pool of inSize individuals with inObjectives objectives drawn from
// inLevels values (few levels give ties and duplicates; 0 gives continuous
// values on a noisy front, so that later fronts are long).
Beagle::Individual::Bag randomPool(std::mt19937& ioRandom, unsigned int inSize, unsigned int inObjectives,
                                   unsigned int inLevels, FitnessKind inKind)
{
	Beagle::Individual::Bag                lPool;
	std::uniform_int_distribution<int>     lLevel(0, (inLevels == 0) ? 0 : int(inLevels) - 1);
	std::uniform_real_distribution<double> lUniform(0.0, 1.0);
	for(unsigned int i = 0; i < inSize; ++i) {
		std::vector<double> lValues(inObjectives);
		double              lRest = 1.0;
		for(unsigned int k = 0; k < inObjectives; ++k) {
			if(inLevels != 0) {
				lValues[k] = double(lLevel(ioRandom));
			} else {
				lValues[k] = (k + 1 == inObjectives) ? lRest : lRest * lUniform(ioRandom);
				lRest -= lValues[k];
				lValues[k] -= 0.3 * lUniform(ioRandom);
			}
		}
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		if(inKind == eMax)
			lIndividual->setFitness(new Beagle::EMO::FitnessMultiObj(lValues));
		else if(inKind == eMin)
			lIndividual->setFitness(new Beagle::EMO::FitnessMultiObjMin(lValues));
		else
			lIndividual->setFitness(new MixedFitness(lValues));
		lPool.push_back(lIndividual);
	}
	return lPool;
}

// The fronts of the 4.0.0 copy with each front in increasing index: the
// output of the two-objective sort of 4.1.0 (W5, E2).
SortNSGA2Op::Fronts canonicalFronts(SortNSGA2Op::Fronts inFronts)
{
	for(std::vector<unsigned int>& lFront : inFronts) std::sort(lFront.begin(), lFront.end());
	return inFronts;
}

// Checks the 4.1.0 sort against the 4.0.0 copy for several stop values: the
// same fronts in the same order, or, when inCanonical is true (two-objective
// pools of exact FitnessMultiObj or FitnessMultiObjMin), the same fronts with
// each front in increasing index.
void checkSortMatchesReference(const Beagle::Individual::Bag& inPool, bool inCanonical = false)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	SortNSGA2Op               lOp;
	const unsigned int        lSize = inPool.size();
	std::vector<unsigned int> lStops = {0, 1, 2, lSize / 3, lSize / 2, lSize - (lSize > 0 ? 1 : 0), lSize};
	for(unsigned int lStop : lStops) {
		CAPTURE(lSize);
		CAPTURE(lStop);
		CAPTURE(inCanonical);
		SortNSGA2Op::Fronts lFronts;
		lOp.sortFastND(lFronts, lStop, inPool, lContext);
		SortNSGA2Op::Fronts lReference = referenceSortFastND(lStop, inPool);
		if(inCanonical) lReference = canonicalFronts(lReference);
		CHECK(lFronts == lReference);
	}
}

// True if the 4.0.0 order of some front differs from increasing index, so
// that a check of the exact 4.0.0 order tells the two sorts apart.
bool orderTellsSortsApart(const Beagle::Individual::Bag& inPool)
{
	SortNSGA2Op::Fronts lReference = referenceSortFastND(inPool.size(), inPool);
	return lReference != canonicalFronts(lReference);
}

} // namespace

TEST_CASE("NSGA2Op::sortFastND gives the fronts and the in-front order of Open BEAGLE 4.0.0 for three objectives")
{
	// 4.1.0 W1 (E1): fitnesses read once, a fused dominance test for exact
	// FitnessMultiObj / FitnessMultiObjMin pools, a bit matrix for the dominated
	// sets and, under OpenMP, a row-parallel loop from 512 individuals. The
	// fronts must be those of 4.0.0, element for element.
	std::mt19937 lRandom(20261219);
	for(FitnessKind lKind : {eMax, eMin}) {
		for(unsigned int lLevels : {0u, 3u, 6u}) {
			for(unsigned int lSize : {1u, 2u, 7u, 60u, 200u, 700u}) {
				CAPTURE(int(lKind));
				CAPTURE(lLevels);
				checkSortMatchesReference(randomPool(lRandom, lSize, 3, lLevels, lKind));
			}
		}
	}
	// All individuals equal: one front holding the whole pool.
	checkSortMatchesReference(randomPool(lRandom, 600, 3, 1, eMax));
}

TEST_CASE("NSGA2Op::sortFastND gives the fronts of Open BEAGLE 4.0.0 for two objectives, each front in increasing index")
{
	// 4.1.0 W5 (E2): two-objective pools of exact FitnessMultiObj or
	// FitnessMultiObjMin are sorted in O(P log P). The fronts, and where the
	// sort stops, are those of 4.0.0 (Deb's algorithm, the copy above); each
	// front lists its individuals in increasing index (4.0.0: order of
	// discovery for the fronts after the first).
	std::mt19937 lRandom(20261220);
	for(FitnessKind lKind : {eMax, eMin}) {
		for(unsigned int lLevels : {0u, 2u, 3u, 6u, 40u}) {
			for(unsigned int lSize : {1u, 2u, 3u, 7u, 60u, 200u, 700u, 5000u}) {
				if((lSize == 5000u) && (lLevels != 0u) && (lLevels != 6u)) continue;
				CAPTURE(int(lKind));
				CAPTURE(lLevels);
				checkSortMatchesReference(randomPool(lRandom, lSize, 2, lLevels, lKind), true);
			}
		}
	}
	// Degenerate pools: all equal (one front), a chain (one individual per
	// front), all tied on objective 0, all tied on objective 1, duplicated
	// points in reverse order.
	checkSortMatchesReference(randomPool(lRandom, 600, 2, 1, eMax), true);
	for(FitnessKind lKind : {eMax, eMin}) {
		std::vector<std::vector<double>> lChain, lTie0, lTie1, lDup;
		for(unsigned int i = 0; i < 300; ++i) {
			lChain.push_back({double((i * 7) % 300), double((i * 7) % 300)});
			lTie0.push_back({1.0, double((i * 11) % 50)});
			lTie1.push_back({double((i * 13) % 40), -2.0});
			lDup.push_back({double((299 - i) / 3), double(i / 3 % 5)});
		}
		for(const auto* lValues : {&lChain, &lTie0, &lTie1, &lDup}) {
			Beagle::Individual::Bag lPool;
			for(const std::vector<double>& lFitness : *lValues) {
				Beagle::Individual::Handle lIndividual = new Beagle::Individual;
				if(lKind == eMax)
					lIndividual->setFitness(new Beagle::EMO::FitnessMultiObj(lFitness));
				else
					lIndividual->setFitness(new Beagle::EMO::FitnessMultiObjMin(lFitness));
				lPool.push_back(lIndividual);
			}
			checkSortMatchesReference(lPool, true);
		}
	}
}

TEST_CASE("NSGA2Op::sortFastND lists a later front of a two-objective pool in increasing index")
{
	// Deb's propagation finds 3 (dominated by 0) before 2 (dominated by 1), and
	// 4.0.0 gave the second front {3, 2}; 4.1.0 gives {2, 3}. Equal points
	// (4 and 5) share a front.
	Beagle::Deme::Handle    lDeme = makeDeme({{5.0, 1.0}, {1.0, 5.0}, {0.0, 4.0}, {4.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}});
	Beagle::Individual::Bag lPool(*lDeme);
	Beagle::System::Handle  lSystem = new Beagle::System;
	Beagle::Context         lContext;
	lContext.setSystemHandle(lSystem);
	SortNSGA2Op         lOp;
	SortNSGA2Op::Fronts lFronts;
	lOp.sortFastND(lFronts, 6, lPool, lContext);
	CHECK(referenceSortFastND(6, lPool) == SortNSGA2Op::Fronts{{0, 1}, {3, 2}, {4, 5}});
	CHECK(lFronts == SortNSGA2Op::Fronts{{0, 1}, {2, 3}, {4, 5}});
	// The sort stops after the front that reaches inSortStop.
	lOp.sortFastND(lFronts, 3, lPool, lContext);
	CHECK(lFronts == SortNSGA2Op::Fronts{{0, 1}, {2, 3}});
	lOp.sortFastND(lFronts, 2, lPool, lContext);
	CHECK(lFronts == SortNSGA2Op::Fronts{{0, 1}});
	// A tie on objective 0: (1, 1) dominates (1, 0).
	Beagle::Deme::Handle    lTie = makeDeme({{1.0, 0.0}, {1.0, 1.0}, {0.0, 2.0}});
	Beagle::Individual::Bag lTiePool(*lTie);
	lOp.sortFastND(lFronts, 3, lTiePool, lContext);
	CHECK(lFronts == SortNSGA2Op::Fronts{{1, 2}, {0}});
}

TEST_CASE("NSGA2Op::sortFastND takes the generic path for a user fitness, an invalid fitness or a NaN, and matches 4.0.0")
{
	std::mt19937 lRandom(42);
	// A user subclass whose isDominated() mixes directions: the fast path would
	// treat it as FitnessMultiObj and get other fronts.
	for(unsigned int lSize : {50u, 600u}) {
		Beagle::Individual::Bag lMixed = randomPool(lRandom, lSize, 2, 5, eMixed);
		checkSortMatchesReference(lMixed);
		if(lSize == 600u) CHECK(orderTellsSortsApart(lMixed));
		// The test is meaningful: the mixed pool sorted as plain maximization differs.
		Beagle::Individual::Bag lAsMax;
		for(unsigned int i = 0; i < lMixed.size(); ++i) {
			const Beagle::EMO::FitnessMultiObj& lFitness =
				Beagle::castObjectT<const Beagle::EMO::FitnessMultiObj&>(*lMixed[i]->getFitness());
			Beagle::Individual::Handle lIndividual = new Beagle::Individual;
			lIndividual->setFitness(new Beagle::EMO::FitnessMultiObj(lFitness));
			lAsMax.push_back(lIndividual);
		}
		CHECK(referenceSortFastND(lSize, lAsMax) != referenceSortFastND(lSize, lMixed));
	}
	for(unsigned int lSize : {40u, 600u}) {
		// One invalid fitness (neither dominates nor is dominated).
		Beagle::Individual::Bag lInvalid = randomPool(lRandom, lSize, 2, 4, eMax);
		lInvalid[lSize / 2]->getFitness()->setInvalid();
		checkSortMatchesReference(lInvalid);
		if(lSize == 600u) CHECK(orderTellsSortsApart(lInvalid));
		// NaN objectives (a NaN coordinate is skipped by isDominated()): every
		// seventh individual with three objectives; one individual with two (W5:
		// the two-objective sort must not take a pool with a NaN; more NaN make
		// a dominance cycle of the whole pool, and a one-front pool would not
		// tell the sorts apart).
		for(FitnessKind lKind : {eMax, eMin}) {
			for(unsigned int lObjectives : {2u, 3u}) {
				Beagle::Individual::Bag lNaN = randomPool(lRandom, lSize, lObjectives, (lObjectives == 2u) ? 0u : 4u, lKind);
				for(unsigned int i = ((lObjectives == 2u) ? lSize / 2 : 0u); i < lSize; i += ((lObjectives == 2u) ? lSize : 7u)) {
					Beagle::EMO::FitnessMultiObj& lFitness =
						Beagle::castObjectT<Beagle::EMO::FitnessMultiObj&>(*lNaN[i]->getFitness());
					lFitness[i % lObjectives] = std::nan("");
				}
				checkSortMatchesReference(lNaN);
				if((lSize == 600u) && (lObjectives == 2u)) CHECK(orderTellsSortsApart(lNaN));
			}
		}
	}
}

TEST_CASE("NSGA-II crowding distance leaves out individuals with a NaN objective and places them last")
{
	// In 4.0.0 a NaN objective made the comparisons of std::sort inconsistent
	// (undefined behaviour). 4.1.0 leaves such individuals out: the others get
	// the distances they get without them, and they come last, by decreasing
	// index, with a NaN distance.
	std::mt19937                           lRandom(7);
	std::uniform_real_distribution<double> lUniform(0.0, 10.0);
	for(unsigned int lSize : {3u, 10u, 40u, 200u}) {
		std::vector<std::vector<double>> lAll;
		std::vector<std::vector<double>> lClean;
		std::vector<unsigned int>        lCleanIndex;
		std::vector<unsigned int>        lNaNIndex;
		for(unsigned int i = 0; i < lSize; ++i) {
			std::vector<double> lValues = {lUniform(lRandom), lUniform(lRandom)};
			if((i % 5 == 1) && (i + 1 < lSize)) {
				lValues[i % 2] = std::nan("");
				lNaNIndex.push_back(i);
			} else {
				lClean.push_back(lValues);
				lCleanIndex.push_back(i);
			}
			lAll.push_back(lValues);
		}
		CAPTURE(lSize);
		SortNSGA2Op             lOp;
		Beagle::Deme::Handle    lAllDeme = makeDeme(lAll);
		Beagle::Deme::Handle    lCleanDeme = makeDeme(lClean);
		Beagle::Individual::Bag lAllPool(*lAllDeme);
		Beagle::Individual::Bag lCleanPool(*lCleanDeme);
		SortNSGA2Op::Distances  lAllDistances;
		SortNSGA2Op::Distances  lCleanDistances;
		lOp.evalCrowdingDistance(lAllDistances, lAllPool);
		lOp.evalCrowdingDistance(lCleanDistances, lCleanPool);
		REQUIRE(lAllDistances.size() == lSize);
		REQUIRE(lCleanDistances.size() == lClean.size());
		// The clean individuals first, in the clean order, with the same distances.
		for(unsigned int i = 0; i < lCleanDistances.size(); ++i) {
			CAPTURE(i);
			CHECK(lAllDistances[i].second == lCleanIndex[lCleanDistances[i].second]);
			CHECK(lAllDistances[i].first == lCleanDistances[i].first);
		}
		// Then the NaN individuals, by decreasing index.
		for(unsigned int i = 0; i < lNaNIndex.size(); ++i) {
			CAPTURE(i);
			const auto& lEntry = lAllDistances[lCleanDistances.size() + i];
			CHECK(std::isnan(lEntry.first));
			CHECK(lEntry.second == lNaNIndex[lNaNIndex.size() - 1 - i]);
		}
	}
	// Only NaN individuals.
	Beagle::Deme::Handle    lDeme = makeDeme({{std::nan(""), 1.0}, {2.0, std::nan("")}});
	Beagle::Individual::Bag lPool(*lDeme);
	SortNSGA2Op::Distances  lDistances;
	SortNSGA2Op().evalCrowdingDistance(lDistances, lPool);
	REQUIRE(lDistances.size() == 2);
	CHECK(lDistances[0].second == 1);
	CHECK(lDistances[1].second == 0);
}

namespace
{

// Exposes NPGA2Op's evalNicheCount() and parameters.
class NicheNPGA2Op : public Beagle::EMO::NPGA2Op
{
public:
	using Beagle::EMO::NPGA2Op::evalNicheCount;
	using Beagle::EMO::NPGA2Op::mNicheRadius;
	using Beagle::EMO::NPGA2Op::mNumberParticipants;
};

// Copy of the NPGA2Op::operate() of Open BEAGLE 4.0.0, which calls
// evalNicheCount() over the selected individuals for every tied participant.
void referenceNPGA2(NicheNPGA2Op& ioOp, Beagle::Deme& ioDeme, Beagle::Context& ioContext)
{
	if(ioDeme.size() == 0) return;
	std::vector<bool>       lAlreadySelected(ioDeme.size(), false);
	Beagle::Individual::Bag lSelected;
	const Beagle::Factory&  lFactory = ioContext.getSystem().getFactory();
	for(unsigned int i = 0; i < ioDeme.size(); ++i) {
		unsigned int              lFirst = ioContext.getSystem().getRandomizer().rollInteger(0, ioDeme.size() - 1);
		std::vector<unsigned int> lND(1, lFirst);
		for(unsigned int j = 1; j < ioOp.mNumberParticipants->getWrappedValue(); ++j) {
			unsigned int            lParticipant = ioContext.getSystem().getRandomizer().rollInteger(0, ioDeme.size() - 1);
			bool                    lIsDominated = false;
			Beagle::Fitness::Handle lPartFitness = ioDeme[lParticipant]->getFitness();
			for(unsigned int k = 0; k < lND.size();) {
				Beagle::Fitness::Handle lFitnessNDk = ioDeme[lND[k]]->getFitness();
				if(lPartFitness->isDominated(*lFitnessNDk)) {
					lIsDominated = true;
				} else if(lFitnessNDk->isDominated(*lPartFitness)) {
					lND.erase(lND.begin() + k);
					continue;
				}
				++k;
			}
			if(lIsDominated == false) lND.push_back(lParticipant);
		}
		unsigned int lWinner = lND[0];
		if(lND.size() > 1) {
			float lLowest = ioOp.evalNicheCount(*ioDeme[lND[0]], lSelected);
			for(unsigned int j = 1; j < lND.size(); ++j) {
				float lCount = ioOp.evalNicheCount(*ioDeme[lND[j]], lSelected);
				if(lCount < lLowest) {
					lLowest = lCount;
					lWinner = lND[j];
				}
			}
		}
		if(lAlreadySelected[lWinner]) {
			Beagle::Individual::Alloc::Handle lAlloc =
				Beagle::castHandleT<Beagle::Individual::Alloc>(lFactory.getAllocator(ioDeme[lWinner]->getType()));
			Beagle::Individual::Handle lCopy = Beagle::castHandleT<Beagle::Individual>(lAlloc->allocate());
			lCopy->copy(*ioDeme[lWinner], ioContext.getSystem());
			lSelected.push_back(lCopy);
		} else {
			lSelected.push_back(ioDeme[lWinner]);
			lAlreadySelected[lWinner] = true;
		}
	}
	for(unsigned int j = 0; j < ioDeme.size(); ++j) ioDeme[j] = lSelected[j];
}

// Index in the original deme of each individual of the new deme (copies are
// matched by fitness value), so that two selections can be compared.
std::vector<int> selectedIndices(const Beagle::Deme& inNew, const std::vector<Beagle::Individual::Handle>& inOriginal)
{
	std::vector<int> lIndices;
	for(unsigned int i = 0; i < inNew.size(); ++i) {
		int lIndex = -1;
		for(unsigned int k = 0; k < inOriginal.size(); ++k) {
			if(inNew[i] == inOriginal[k]) lIndex = int(k);
		}
		if(lIndex < 0) {
			// A copy: -1 - the index of the first original with the same fitness values.
			for(unsigned int k = 0; (k < inOriginal.size()) && (lIndex < 0); ++k) {
				if(inNew[i]->getFitness()->isEqual(*inOriginal[k]->getFitness())) lIndex = -1 - int(k);
			}
		}
		lIndices.push_back(lIndex);
	}
	return lIndices;
}

} // namespace

TEST_CASE("NPGA2Op niche counts give the selections of Open BEAGLE 4.0.0 bit for bit")
{
	// 4.1.0 W1 (E3): operate() keeps a niche count per deme index and adds only
	// the terms of the individuals selected since it was last needed. The
	// winners, and so the niche counts that decide the ties, must equal those of
	// the 4.0.0 operate(), which recomputes evalNicheCount() each time.
	// 4.1.0 wave 6 (s8b): exact FitnessMultiObj and FitnessMultiObjMin demes take
	// the contiguous path of operate(); both kinds are checked.
	std::mt19937 lRandom(99);
	for(FitnessKind lKind : {eMax, eMin})
		for(unsigned int lTournSize : {2u, 4u, 7u}) {
			for(float lRadius : {0.0f, 0.05f, 0.3f, 2.0f}) {
				for(unsigned int lObjectives : {2u, 3u}) {
					for(unsigned int lLevels : {0u, 4u}) {
						CAPTURE(lTournSize);
						CAPTURE(lRadius);
						CAPTURE(lObjectives);
						CAPTURE(lLevels);
						CAPTURE(int(lKind));
						Beagle::System::Handle lSystem = new Beagle::System;
						lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
						NicheNPGA2Op lOp;
						lOp.registerParams(*lSystem);
						lOp.mNumberParticipants->getWrappedValue() = lTournSize;
						lOp.mNicheRadius->getWrappedValue() = lRadius;
						Beagle::Context lContext;
						lContext.setSystemHandle(lSystem);
						lContext.setDemeIndex(0);

						Beagle::Individual::Bag                 lPool = randomPool(lRandom, 80, lObjectives, lLevels, lKind);
						std::vector<Beagle::Individual::Handle> lOriginal;
						for(unsigned int i = 0; i < lPool.size(); ++i) lOriginal.push_back(lPool[i]);
						Beagle::Deme::Handle lNew = new Beagle::Deme;
						Beagle::Deme::Handle lRef = new Beagle::Deme;
						for(unsigned int i = 0; i < lPool.size(); ++i) {
							lNew->push_back(lPool[i]);
							lRef->push_back(lPool[i]);
						}
						lContext.setDemeHandle(lNew);
						for(unsigned int lRound = 0; lRound < 3; ++lRound) {
							lSystem->getRandomizer().seed(lRound + 1);
							lOp.operate(*lNew, lContext);
							const std::string lStateNew = lSystem->getRandomizer().getState();
							lSystem->getRandomizer().seed(lRound + 1);
							referenceNPGA2(lOp, *lRef, lContext);
							CHECK(lSystem->getRandomizer().getState() == lStateNew);
							CHECK(selectedIndices(*lNew, lOriginal) == selectedIndices(*lRef, lOriginal));
							// Next round from the reference result, on both sides.
							for(unsigned int i = 0; i < lRef->size(); ++i) (*lNew)[i] = (*lRef)[i];
							lOriginal.clear();
							for(unsigned int i = 0; i < lRef->size(); ++i) lOriginal.push_back((*lRef)[i]);
						}
					}
				}
			}
		}
}

TEST_CASE("NSGA2Op::sortFastND ends on a dominance cycle (NaN objectives) with the individuals left as the last front")
{
	// NaN comparisons are skipped by FitnessMultiObj::isDominated(), so a
	// dominates b, b dominates c and c dominates a here; 4.0.0 added empty
	// fronts forever.
	const double            lNaN = std::nan("");
	Beagle::Deme::Handle    lDeme = makeDeme({{5.0, 5.0, 5.0}, {2.0, lNaN, 0.0}, {1.0, 1.0, lNaN}, {lNaN, 0.0, 1.0}});
	Beagle::Individual::Bag lPool(*lDeme);
	Beagle::System::Handle  lSystem = new Beagle::System;
	Beagle::Context         lContext;
	lContext.setSystemHandle(lSystem);
	SortNSGA2Op         lOp;
	SortNSGA2Op::Fronts lFronts;
	lOp.sortFastND(lFronts, 4, lPool, lContext);
	REQUIRE(lFronts.size() == 2);
	CHECK(lFronts[0] == std::vector<unsigned int>{0});
	CHECK(lFronts[1] == std::vector<unsigned int>{1, 2, 3});
	// Without the dominating individual, the cycle is the first front.
	Beagle::Individual::Bag lCycle;
	for(unsigned int i = 1; i < 4; ++i) lCycle.push_back(lPool[i]);
	lOp.sortFastND(lFronts, 1, lCycle, lContext);
	REQUIRE(lFronts.size() == 1);
	CHECK(lFronts[0] == std::vector<unsigned int>{0, 1, 2});
}

namespace
{

// A FitnessMultiObjMin subclass: same dominance, but not the exact type, so
// ParetoFrontHOF and NPGA2Op take their virtual paths for it.
class SubMinFitness : public Beagle::EMO::FitnessMultiObjMin
{
public:
	explicit SubMinFitness(const std::vector<double>& inValues) :
		Beagle::EMO::FitnessMultiObjMin(inValues)
	{ }
};

// Copy of ParetoFrontHOF::updateWithDeme() of Open BEAGLE 4.0.0 (virtual
// isDominated() and isIdentical() on every entry), on a vector of handles.
void referenceFrontUpdate(std::vector<Beagle::Individual::Handle>& ioFront, const Beagle::Individual::Handle& inIndividual)
{
	bool lIsDominated = false;
	for(unsigned int j = 0; j < ioFront.size(); ++j) {
		if(inIndividual->getFitness()->isDominated(*ioFront[j]->getFitness())) {
			lIsDominated = true;
			break;
		} else if(ioFront[j]->getFitness()->isDominated(*inIndividual->getFitness())) {
			ioFront.erase(ioFront.begin() + j);
			--j;
		}
	}
	if(lIsDominated) return;
	for(unsigned int k = 0; k < ioFront.size(); ++k) {
		if(inIndividual->isIdentical(*ioFront[k])) return;
	}
	ioFront.push_back(inIndividual);
}

// The objectives of each entry, in entry order.
std::vector<std::vector<double>> frontValues(const Beagle::EMO::ParetoFrontHOF& inFront)
{
	std::vector<std::vector<double>> lValues;
	for(unsigned int i = 0; i < inFront.size(); ++i) {
		const Beagle::EMO::FitnessMultiObj& lFitness =
			Beagle::castObjectT<const Beagle::EMO::FitnessMultiObj&>(*inFront[i].mIndividual->getFitness());
		lValues.push_back(std::vector<double>(lFitness.begin(), lFitness.end()));
	}
	return lValues;
}

std::vector<std::vector<double>> frontValues(const std::vector<Beagle::Individual::Handle>& inFront)
{
	std::vector<std::vector<double>> lValues;
	for(const Beagle::Individual::Handle& lIndividual : inFront) {
		const Beagle::EMO::FitnessMultiObj& lFitness =
			Beagle::castObjectT<const Beagle::EMO::FitnessMultiObj&>(*lIndividual->getFitness());
		lValues.push_back(std::vector<double>(lFitness.begin(), lFitness.end()));
	}
	return lValues;
}

} // namespace

TEST_CASE("ParetoFrontHOF keeps the front of Open BEAGLE 4.0.0 for FitnessMultiObj and FitnessMultiObjMin")
{
	// 4.1.0 wave 6 (s8b): exact FitnessMultiObj and FitnessMultiObjMin fitnesses
	// take the inline path (contiguous objectives); the entries, and their order,
	// must be those of the 4.0.0 algorithm. No shipped example uses
	// FitnessMultiObjMin, so this is its coverage.
	std::mt19937 lRandom(5);
	for(FitnessKind lKind : {eMax, eMin}) {
		for(unsigned int lObjectives : {2u, 3u}) {
			for(unsigned int lLevels : {0u, 3u, 6u}) {
				CAPTURE(int(lKind));
				CAPTURE(lObjectives);
				CAPTURE(lLevels);
				Beagle::System::Handle lSystem = new Beagle::System;
				lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
				Beagle::Context lContext;
				lContext.setSystemHandle(lSystem);
				Beagle::EMO::ParetoFrontHOF             lFront;
				Beagle::EMO::ParetoFrontHOF             lSingle;
				std::vector<Beagle::Individual::Handle> lReference;
				for(unsigned int lRound = 0; lRound < 4; ++lRound) {
					Beagle::Individual::Bag lPool = randomPool(lRandom, 60, lObjectives, lLevels, lKind);
					Beagle::Deme::Handle    lDeme = new Beagle::Deme;
					for(unsigned int i = 0; i < lPool.size(); ++i) lDeme->push_back(lPool[i]);
					lContext.setDemeHandle(lDeme);
					lFront.updateWithDeme(1, *lDeme, lContext);
					for(unsigned int i = 0; i < lDeme->size(); ++i) {
						lSingle.updateWithIndividual(1, *(*lDeme)[i], lContext);
						referenceFrontUpdate(lReference, (*lDeme)[i]);
					}
					REQUIRE(frontValues(lFront) == frontValues(lReference));
					REQUIRE(frontValues(lSingle) == frontValues(lReference));
				}
				if(lLevels == 0) CHECK(lReference.size() > 1);  // level pools often have one dominating point
			}
		}
	}
}

TEST_CASE("ParetoFrontHOF sees an entry given a new individual between two updates")
{
	// The objective mirror is checked against the entries' individuals at each
	// update: an entry given another individual (other objectives, or a fitness
	// of another type) is taken as it is now. An individual modified in place
	// breaks the rule of the class; Debug builds report it.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	auto lMinIndividual = [](const std::vector<double>& inValues) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EMO::FitnessMultiObjMin(inValues));
		return lIndividual;
	};
	auto lMinDeme = [&](const std::vector<std::vector<double>>& inValues) {
		Beagle::Deme::Handle lDeme = new Beagle::Deme;
		for(const std::vector<double>& lValues : inValues) lDeme->push_back(lMinIndividual(lValues));
		return lDeme;
	};
	Beagle::EMO::ParetoFrontHOF lFront;
	Beagle::Deme::Handle        lFirst = lMinDeme({{1.0, 4.0}, {4.0, 1.0}});
	lContext.setDemeHandle(lFirst);
	REQUIRE(lFront.updateWithDeme(1, *lFirst, lContext));
	REQUIRE(lFront.size() == 2);

	// Entry {1, 4} replaced by {9, 9}: {2, 5} now dominates it (minimized).
	lFront[0].mIndividual = lMinIndividual({9.0, 9.0});
	Beagle::Deme::Handle lSecond = lMinDeme({{2.0, 5.0}});
	CHECK(lFront.updateWithDeme(1, *lSecond, lContext));
	CHECK(frontValues(lFront) == std::vector<std::vector<double>>({{4.0, 1.0}, {2.0, 5.0}}));

	// The same through updateWithIndividual.
	lFront[1].mIndividual = lMinIndividual({7.0, 7.0});
	CHECK(lFront.updateWithIndividual(1, *lMinIndividual({3.0, 6.0}), lContext));
	CHECK(frontValues(lFront) == std::vector<std::vector<double>>({{4.0, 1.0}, {3.0, 6.0}}));

	// An entry given a fitness subclass: the virtual path, same decisions.
	Beagle::Individual::Handle lSub = new Beagle::Individual;
	lSub->setFitness(new SubMinFitness({0.5, 0.5}));
	lFront[0].mIndividual = lSub;
	Beagle::Deme::Handle lFourth = lMinDeme({{1.0, 1.0}, {0.25, 8.0}});
	CHECK(lFront.updateWithDeme(1, *lFourth, lContext));
	CHECK(frontValues(lFront) == std::vector<std::vector<double>>({{0.5, 0.5}, {3.0, 6.0}, {0.25, 8.0}}));

	// Cleared, then refilled: the mirror is rebuilt.
	CHECK(lFront.updateWithDeme(0, *lFourth, lContext));
	CHECK(lFront.size() == 0);
	CHECK(lFront.updateWithDeme(1, *lFirst, lContext));
	CHECK(frontValues(lFront) == std::vector<std::vector<double>>({{1.0, 4.0}, {4.0, 1.0}}));

	// An update with a size of 0 releases the individuals the mirror holds.
	Beagle::Individual::Handle lHeld = lFront[1].mIndividual;
	CHECK(lHeld->getRefCounter() == 3);  // lHeld, the entry and the mirror
	CHECK(lFront.updateWithDeme(0, *lFirst, lContext));
	CHECK(lHeld->getRefCounter() == 1);
	CHECK(lFront.updateWithDeme(1, *lFirst, lContext));

#ifndef BEAGLE_NDEBUG
	// Modified in place: reported in Debug builds.
	Beagle::castObjectT<Beagle::EMO::FitnessMultiObjMin&>(*lFront[0].mIndividual->getFitness())[0] = 9.0;
	CHECK_THROWS_AS(lFront.updateWithIndividual(1, *lMinIndividual({2.0, 5.0}), lContext), Beagle::RunTimeException);
#endif
}

TEST_CASE("ParetoFrontHOF adds an individual identical in fitness but not in genotype")
{
	// The inline filter calls isIdentical() only for entries with equal
	// objectives; an individual whose objectives equal an entry's but whose
	// genotype differs is still added, and a true duplicate is not.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(1));
	lSystem->addPackage(new Beagle::EMO::PackageMultiObj);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	auto lIndividual = [](double inA, double inB, bool inBit) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EMO::FitnessMultiObjMin(std::vector<double>({inA, inB})));
		lIndividual->push_back(new Beagle::BitStr::BitString(1, inBit));
		return lIndividual;
	};
	Beagle::EMO::ParetoFrontHOF lFront;
	CHECK(lFront.updateWithIndividual(1, *lIndividual(1.0, 2.0, false), lContext));
	CHECK(lFront.updateWithIndividual(1, *lIndividual(1.0, 2.0, true), lContext));
	CHECK_FALSE(lFront.updateWithIndividual(1, *lIndividual(1.0, 2.0, true), lContext));
	CHECK(lFront.size() == 2);
}
