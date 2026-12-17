// Evolution strategies (Open BEAGLE 4.0, Phase 10): the ES, SA-ES and CMA-ES
// operators checked against their reference algorithms.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/ES.hpp"
#include "Beagle/SAES.hpp"

#include <cmath>
#include <utility>
#include <vector>

namespace
{

// An SA-ES individual with one vector of (value, strategy) pairs and the given fitness.
Beagle::Individual::Handle makePairIndividual(const std::vector<std::pair<double, double>>& inPairs,
                                              double                                        inFitness)
{
	Beagle::SAES::PairVector::Handle lVector = new Beagle::SAES::PairVector;
	for(const std::pair<double, double>& lPair : inPairs) {
		lVector->push_back(Beagle::SAES::Pair(lPair.first, lPair.second));
	}
	Beagle::Individual::Handle lIndividual = new Beagle::Individual;
	lIndividual->push_back(lVector);
	lIndividual->setFitness(new Beagle::EC::FitnessSimple(inFitness));
	return lIndividual;
}

// A context on a system with the SA-ES package (vectors of inSize pairs).
Beagle::System::Handle makeSAESSystem(unsigned int inSize)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::SAES::Package(inSize));
	return lSystem;
}

// The log(n + 1) - log(i + 1) rank weights of a pool of size n, normalised.
std::vector<double> rankWeights(unsigned int inSize)
{
	std::vector<double> lWeights(inSize);
	double              lSum = 0.0;
	for(unsigned int i = 0; i < inSize; ++i) {
		lWeights[i] = std::log(double(inSize + 1)) - std::log(double(i + 1));
		lSum += lWeights[i];
	}
	for(double& lWeight : lWeights) lWeight /= lSum;
	return lWeights;
}

} // namespace

TEST_CASE("SA-ES recombination: the child pair is the plain mean of the parents' values and strategies")
{
	// es-emo-01: each child strategy started at 1.0 (the default Pair strategy),
	// so the child got (1 + sum of strategies) / n instead of the mean.
	Beagle::System::Handle lSystem = makeSAESSystem(2);
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::Individual::Bag lPool;
	lPool.push_back(makePairIndividual({{1.0, 0.5}, {3.0, 2.0}}, 2.0));
	lPool.push_back(makePairIndividual({{3.0, 1.5}, {5.0, 4.0}}, 1.0));

	Beagle::SAES::RecombinationOp lOp;
	Beagle::Individual::Handle    lChild = lOp.recombine(lPool, lContext);
	REQUIRE(lChild->size() == 1);
	const Beagle::SAES::PairVector& lVector = Beagle::castObjectT<const Beagle::SAES::PairVector&>(*(*lChild)[0]);
	REQUIRE(lVector.size() == 2);
	CHECK(lVector[0].mValue == doctest::Approx(2.0));
	CHECK(lVector[0].mStrategy == doctest::Approx(1.0));
	CHECK(lVector[1].mValue == doctest::Approx(4.0));
	CHECK(lVector[1].mStrategy == doctest::Approx(3.0));
}

TEST_CASE("SA-ES weighted recombination: the child strategy is the weighted mean of the parents' strategies")
{
	// es-emo-01, weighted variant: the sums also started at strategy 1.0.
	Beagle::System::Handle lSystem = makeSAESSystem(1);
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::Individual::Bag lPool;
	lPool.push_back(makePairIndividual({{1.0, 0.5}}, 2.0));
	lPool.push_back(makePairIndividual({{3.0, 1.5}}, 1.0));

	Beagle::SAES::RecombinationWeightedOp lOp;
	Beagle::Individual::Handle            lChild = lOp.recombine(lPool, lContext);
	const Beagle::SAES::PairVector&       lVector = Beagle::castObjectT<const Beagle::SAES::PairVector&>(*(*lChild)[0]);
	REQUIRE(lVector.size() == 1);
	const std::vector<double> lW = rankWeights(2);
	CHECK(lVector[0].mValue == doctest::Approx((lW[0] * 1.0) + (lW[1] * 3.0)));
	CHECK(lVector[0].mStrategy == doctest::Approx((lW[0] * 0.5) + (lW[1] * 1.5)));
}
