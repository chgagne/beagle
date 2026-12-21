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

// Evolution strategies (Open BEAGLE 4.0, Phase 10): the ES, SA-ES and CMA-ES
// operators checked against their reference algorithms.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/ES.hpp"
#include "Beagle/SAES.hpp"

#include <cmath>
#include <sstream>
#include <string>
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

// A breeder operator that returns a child with the next scripted fitness.
class ScriptedBreederOp : public Beagle::BreederOp
{
public:
	explicit ScriptedBreederOp(std::vector<double> inFitnesses) :
		Beagle::BreederOp("ScriptedBreederOp"),
		mFitnesses(std::move(inFitnesses))
	{ }
	Beagle::Individual::Handle breed(Beagle::Individual::Bag&, const Beagle::BreederNode::Handle&, Beagle::Context&) override
	{
		Beagle::Individual::Handle lChild = new Beagle::Individual;
		lChild->setFitness(new Beagle::EC::FitnessSimple(mFitnesses.at(mNext++)));
		return lChild;
	}
	double getBreedingProba(const Beagle::BreederNode::Handle&) override
	{
		return 1.0;
	}
	void operate(Beagle::Deme&, Beagle::Context&) override
	{ }

private:
	std::vector<double> mFitnesses;
	unsigned int        mNext = 0;
};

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

TEST_CASE("SA-ES quasi-random initialization draws values from N(mean, strategy), on both sides of the mean")
{
	// es-emo-04: the values were mean + U[0,1) * strategy, all above the mean.
	Beagle::System::Handle           lSystem = makeSAESSystem(4);
	Beagle::SAES::InitializationQROp lOp;
	lOp.registerParams(*lSystem);
	Beagle::Object::Handle lMean = lSystem->getRegister()["saes.init.mean"];
	*Beagle::castHandleT<Beagle::DoubleArray>(lMean) = Beagle::DoubleArray(1, 5.0);
	Beagle::Object::Handle lStrategy = lSystem->getRegister()["saes.init.strategy"];
	*Beagle::castHandleT<Beagle::DoubleArray>(lStrategy) = Beagle::DoubleArray(1, 2.0);
	lOp.init(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	const unsigned int lCount = 200;
	unsigned int       lBelow = 0;
	double             lSum = 0.0;
	double             lSumSquares = 0.0;
	for(unsigned int i = 0; i < lCount; ++i) {
		Beagle::Individual lIndividual;
		lOp.initIndividual(lIndividual, lContext);
		REQUIRE(lIndividual.size() == 1);
		const Beagle::SAES::PairVector& lVector = Beagle::castObjectT<const Beagle::SAES::PairVector&>(*lIndividual[0]);
		REQUIRE(lVector.size() == 4);
		for(unsigned int j = 0; j < lVector.size(); ++j) {
			CHECK(lVector[j].mStrategy == 2.0);
			if(lVector[j].mValue < 5.0) ++lBelow;
			lSum += lVector[j].mValue;
			lSumSquares += lVector[j].mValue * lVector[j].mValue;
		}
	}
	const double lN = 4.0 * lCount;
	const double lSampleMean = lSum / lN;
	const double lSampleStdDev = std::sqrt((lSumSquares / lN) - (lSampleMean * lSampleMean));
	CHECK(lBelow > lN / 3.0);
	CHECK(lSampleMean == doctest::Approx(5.0).epsilon(0.05));
	CHECK(lSampleStdDev == doctest::Approx(2.0).epsilon(0.1));
}

TEST_CASE("ES 1/5th rule: each period adapts sigma from that period's success rate, then resets the counters")
{
	// es-emo-02: the counters were never reset and sigma was adapted only after a
	// successful mutation, from the cumulative rate, so a run of failures never
	// reduced it.
	Beagle::System::Handle          lSystem = new Beagle::System;
	Beagle::ES::AdaptOneFifthRuleOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::Register&      lRegister = lSystem->getRegister();
	Beagle::Object::Handle lAlpha = lRegister["es.adapt.alpha"];
	Beagle::castHandleT<Beagle::Double>(lAlpha)->getWrappedValue() = 0.5;
	Beagle::Object::Handle lPeriod = lRegister["es.adapt.period"];
	Beagle::castHandleT<Beagle::UInt>(lPeriod)->getWrappedValue() = 10;
	Beagle::Object::Handle lSigmaEntry = lRegister["fltvec.mutgauss.sigma"];
	Beagle::DoubleArray&   lSigma = *Beagle::castHandleT<Beagle::DoubleArray>(lSigmaEntry);
	lSigma = Beagle::DoubleArray(1, 1.0);
	Beagle::Object::Handle lCountEntry = lRegister["es.adapt.count"];
	Beagle::Object::Handle lSuccessEntry = lRegister["es.adapt.success"];
	const Beagle::UInt&    lCount = *Beagle::castHandleT<Beagle::UInt>(lCountEntry);
	const Beagle::UInt&    lSuccess = *Beagle::castHandleT<Beagle::UInt>(lSuccessEntry);

	// Parent fitness 1; children: 10 failures, then 3 successes in 10, then 2 in 10,
	// then 1 in 10.
	std::vector<double> lScript(10, 0.0);
	for(unsigned int i = 0; i < 10; ++i) lScript.push_back(i < 3 ? 2.0 : 0.0);
	for(unsigned int i = 0; i < 10; ++i) lScript.push_back(i < 2 ? 2.0 : 0.0);
	for(unsigned int i = 0; i < 10; ++i) lScript.push_back(i == 9 ? 2.0 : 0.0);
	Beagle::BreederNode::Handle lChild = new Beagle::BreederNode(new ScriptedBreederOp(lScript));
	Beagle::Individual::Bag     lPool;
	Beagle::Individual::Handle  lParent = new Beagle::Individual;
	lParent->setFitness(new Beagle::EC::FitnessSimple(1.0));
	lPool.push_back(lParent);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setIndividualIndex(0);

	const auto lBreed = [&](unsigned int inTimes) {
		for(unsigned int i = 0; i < inTimes; ++i) lOp.breed(lPool, lChild, lContext);
	};
	lBreed(9);
	CHECK(lSigma[0] == 1.0);
	CHECK(lCount.getWrappedValue() == 9);
	lBreed(1);    // 0 successes in 10: sigma * 0.5
	CHECK(lSigma[0] == 0.5);
	CHECK(lCount.getWrappedValue() == 0);
	CHECK(lSuccess.getWrappedValue() == 0);
	lBreed(10);    // 3 in 10: sigma / 0.5
	CHECK(lSigma[0] == 1.0);
	CHECK(lCount.getWrappedValue() == 0);
	CHECK(lSuccess.getWrappedValue() == 0);
	lBreed(10);    // 2 in 10, exactly 1/5: unchanged
	CHECK(lSigma[0] == 1.0);
	lBreed(10);    // 1 in 10: sigma * 0.5
	CHECK(lSigma[0] == 0.5);
	CHECK(lCount.getWrappedValue() == 0);
}

TEST_CASE("SA-ES mutation: the step uses a N(0,1) draw independent of the strategy update")
{
	// es-emo-03: the same draw N_i multiplied the strategy and made the step.
	// Schwefel's self-adaptation: s'_i = s_i exp(t' N + t N_i), x'_i = x_i + s'_i Z_i,
	// with N, N_i and Z_i independent.
	Beagle::System::Handle   lSystem = makeSAESSystem(3);
	Beagle::SAES::MutationOp lOp;
	lOp.registerParams(*lSystem);
	lSystem->getRandomizer().seed(11);
	Beagle::Randomizer lReplay;
	lReplay.setState(lSystem->getRandomizer().getState());
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	const std::vector<std::pair<double, double>> lStart = {{1.0, 0.5}, {-2.0, 1.0}, {0.5, 2.0}};
	Beagle::Individual::Handle                   lIndividual = makePairIndividual(lStart, 0.0);
	CHECK(lOp.mutate(*lIndividual, lContext));
	const Beagle::SAES::PairVector& lVector = Beagle::castObjectT<const Beagle::SAES::PairVector&>(*(*lIndividual)[0]);

	const double lT = 1.0 / std::sqrt(2.0 * std::sqrt(3.0));
	const double lTPrime = 1.0 / std::sqrt(2.0 * 3.0);
	const double lN = lReplay.rollGaussian(0.0, 1.0);
	for(unsigned int j = 0; j < 3; ++j) {
		CAPTURE(j);
		const double lNi = lReplay.rollGaussian(0.0, 1.0);
		const double lZi = lReplay.rollGaussian(0.0, 1.0);
		const double lStrategy = lStart[j].second * std::exp((lTPrime * lN) + (lT * lNi));
		CHECK(lVector[j].mStrategy == doctest::Approx(lStrategy));
		CHECK(lVector[j].mValue == doctest::Approx(lStart[j].first + (lStrategy * lZi)));
	}
}

TEST_CASE("SA-ES quasi-random mutation: 2n + 1 quasi-random components, the step independent of the strategy update")
{
	// es-emo-03, quasi-random variant: components 0..n-1 go to the strategy
	// updates, component n to the global factor, components n+1..2n to the steps.
	Beagle::System::Handle         lSystem = makeSAESSystem(3);
	Beagle::SAES::InitializationOp lInit;
	lInit.registerParams(*lSystem);
	Beagle::Object::Handle lSize = lSystem->getRegister()["saes.init.vectorsize"];
	Beagle::castHandleT<Beagle::UInt>(lSize)->getWrappedValue() = 3;
	Beagle::SAES::MutationQROp lOp;
	lOp.registerParams(*lSystem);
	lSystem->getRandomizer().seed(13);
	Beagle::Randomizer lReplayRandomizer;
	lReplayRandomizer.setState(lSystem->getRandomizer().getState());
	lOp.init(*lSystem);
	Beagle::QuasiRandom::Handle lQR =
		Beagle::castHandleT<Beagle::QuasiRandom>(lSystem->getComponent("QuasiRandom"));
	CHECK(lQR->getDimensionality() == 7);
	Beagle::QuasiRandom lReplay;
	lReplay.reset(7, lReplayRandomizer);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	const std::vector<std::pair<double, double>> lStart = {{1.0, 0.5}, {-2.0, 1.0}, {0.5, 2.0}};
	Beagle::Individual::Handle                   lIndividual = makePairIndividual(lStart, 0.0);
	CHECK(lOp.mutate(*lIndividual, lContext));
	const Beagle::SAES::PairVector& lVector = Beagle::castObjectT<const Beagle::SAES::PairVector&>(*(*lIndividual)[0]);

	Eigen::VectorXd lG(7);
	lReplay.getGaussianVector(lG);
	const double lT = 1.0 / std::sqrt(2.0 * std::sqrt(3.0));
	const double lTPrime = 1.0 / std::sqrt(2.0 * 3.0);
	for(unsigned int j = 0; j < 3; ++j) {
		CAPTURE(j);
		const double lStrategy = lStart[j].second * std::exp((lTPrime * lG[3]) + (lT * lG[j]));
		CHECK(lVector[j].mStrategy == doctest::Approx(lStrategy));
		CHECK(lVector[j].mValue == doctest::Approx(lStart[j].first + (lStrategy * lG[4 + j])));
	}
}

TEST_CASE("SA-ES quasi-random operators size the shared QuasiRandom component: n for initialization, 2n + 1 with mutation")
{
	// The initialization needs one component per value; the mutation needs 2n + 1
	// (ruling 3b). Both enlarge the shared component only when it is too small, so
	// the order of their init() calls does not matter.
	for(const bool lInitFirst : {true, false}) {
		CAPTURE(lInitFirst);
		Beagle::System::Handle           lSystem = makeSAESSystem(3);
		Beagle::SAES::InitializationQROp lInit;
		lInit.registerParams(*lSystem);
		Beagle::Object::Handle lSize = lSystem->getRegister()["saes.init.vectorsize"];
		Beagle::castHandleT<Beagle::UInt>(lSize)->getWrappedValue() = 3;
		Beagle::SAES::MutationQROp lMutation;
		lMutation.registerParams(*lSystem);
		Beagle::QuasiRandom::Handle lQR =
			Beagle::castHandleT<Beagle::QuasiRandom>(lSystem->getComponent("QuasiRandom"));
		if(lInitFirst) {
			lInit.init(*lSystem);
			CHECK(lQR->getDimensionality() == 3);
			lMutation.init(*lSystem);
		} else {
			lMutation.init(*lSystem);
			lInit.init(*lSystem);
		}
		CHECK(lQR->getDimensionality() == 7);

		// The initialization uses the first n components of the larger vector.
		Beagle::Context lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual lIndividual;
		lInit.initIndividual(lIndividual, lContext);
		CHECK(Beagle::castObjectT<const Beagle::SAES::PairVector&>(*lIndividual[0]).size() == 3);
	}
}

TEST_CASE("ES and SA-ES weighted recombination give the largest weight to the fittest parent, whatever the pool order")
{
	// es-emo-09: the rank weights were applied in pool order. The pool here is
	// worst first; the weights must follow the fitness ranks.
	const std::vector<double> lW = rankWeights(3);
	const double              lExpected = (lW[0] * 30.0) + (lW[1] * 20.0) + (lW[2] * 10.0);

	SUBCASE("ES")
	{
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addPackage(new Beagle::FltVec::Package(1));
		Beagle::Context lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual::Bag lPool;
		for(const double lValue : {10.0, 20.0, 30.0}) {
			Beagle::Individual::Handle lIndividual = new Beagle::Individual;
			lIndividual->push_back(new Beagle::FltVec::FloatVector(1, lValue));
			lIndividual->setFitness(new Beagle::EC::FitnessSimple(lValue));
			lPool.push_back(lIndividual);
		}
		Beagle::ES::RecombinationWeightedOp lOp;
		Beagle::Individual::Handle          lChild = lOp.recombine(lPool, lContext);
		const Beagle::FltVec::FloatVector&  lVector = Beagle::castObjectT<const Beagle::FltVec::FloatVector&>(*(*lChild)[0]);
		REQUIRE(lVector.size() == 1);
		CHECK(lVector[0] == doctest::Approx(lExpected));
		// The caller's pool keeps its order.
		CHECK(Beagle::castObjectT<const Beagle::FltVec::FloatVector&>(*(*lPool[0])[0])[0] == 10.0);
	}
	SUBCASE("SA-ES")
	{
		Beagle::System::Handle lSystem = makeSAESSystem(1);
		Beagle::Context        lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual::Bag lPool;
		for(const double lValue : {10.0, 20.0, 30.0}) lPool.push_back(makePairIndividual({{lValue, lValue / 10.0}}, lValue));
		Beagle::SAES::RecombinationWeightedOp lOp;
		Beagle::Individual::Handle            lChild = lOp.recombine(lPool, lContext);
		const Beagle::SAES::PairVector&       lVector = Beagle::castObjectT<const Beagle::SAES::PairVector&>(*(*lChild)[0]);
		REQUIRE(lVector.size() == 1);
		CHECK(lVector[0].mValue == doctest::Approx(lExpected));
		CHECK(lVector[0].mStrategy == doctest::Approx(lExpected / 10.0));
	}
}

TEST_CASE("ES and SA-ES weighted recombination rank valid fitnesses first when some parents are not evaluated")
{
	// [ES-SAES rev] An invalid FitnessSimple is neither less nor more than any
	// fitness, so IsMorePointerPredicate is not a strict weak order on a pool
	// that mixes valid and invalid fitnesses (undefined behaviour in
	// std::stable_sort; in practice the valid parents were not ranked). Valid
	// parents now come first, best first, then the invalid ones in pool order.
	const std::vector<double> lW = rankWeights(5);
	const double              lExpected = (lW[0] * 30.0) + (lW[1] * 20.0) + (lW[2] * 10.0) + (lW[3] * 99.0) + (lW[4] * 77.0);
	const double              lValues[] = {10.0, 99.0, 30.0, 77.0, 20.0};
	auto                      lInvalidate = [](Beagle::Individual& ioIndividual, double inValue) {
		if((inValue == 99.0) || (inValue == 77.0)) ioIndividual.getFitness()->setInvalid();
	};

	SUBCASE("ES")
	{
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addPackage(new Beagle::FltVec::Package(1));
		Beagle::Context lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual::Bag lPool;
		for(const double lValue : lValues) {
			Beagle::Individual::Handle lIndividual = new Beagle::Individual;
			lIndividual->push_back(new Beagle::FltVec::FloatVector(1, lValue));
			lIndividual->setFitness(new Beagle::EC::FitnessSimple(lValue));
			lInvalidate(*lIndividual, lValue);
			lPool.push_back(lIndividual);
		}
		Beagle::ES::RecombinationWeightedOp lOp;
		Beagle::Individual::Handle          lChild = lOp.recombine(lPool, lContext);
		const Beagle::FltVec::FloatVector&  lVector = Beagle::castObjectT<const Beagle::FltVec::FloatVector&>(*(*lChild)[0]);
		REQUIRE(lVector.size() == 1);
		CHECK(lVector[0] == doctest::Approx(lExpected));
	}
	SUBCASE("SA-ES")
	{
		Beagle::System::Handle lSystem = makeSAESSystem(1);
		Beagle::Context        lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual::Bag lPool;
		for(const double lValue : lValues) {
			lPool.push_back(makePairIndividual({{lValue, lValue / 10.0}}, lValue));
			lInvalidate(*lPool.back(), lValue);
		}
		Beagle::SAES::RecombinationWeightedOp lOp;
		Beagle::Individual::Handle            lChild = lOp.recombine(lPool, lContext);
		const Beagle::SAES::PairVector&       lVector = Beagle::castObjectT<const Beagle::SAES::PairVector&>(*(*lChild)[0]);
		REQUIRE(lVector.size() == 1);
		CHECK(lVector[0].mValue == doctest::Approx(lExpected));
	}
}

TEST_CASE("ES 1/5th rule: a parent without fitness is not compared, and es.adapt.alpha must lie in ]0,1[")
{
	// [ES-SAES rev] The parent's fitness handle was dereferenced unchecked.
	// [ES-SAES] es.adapt.alpha was not validated; a value of 1 or more inverts
	// or disables the rule.
	Beagle::System::Handle          lSystem = new Beagle::System;
	Beagle::ES::AdaptOneFifthRuleOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::Register&           lRegister = lSystem->getRegister();
	Beagle::Object::Handle      lCountEntry = lRegister["es.adapt.count"];
	const Beagle::UInt&         lCount = *Beagle::castHandleT<Beagle::UInt>(lCountEntry);
	Beagle::BreederNode::Handle lChild = new Beagle::BreederNode(new ScriptedBreederOp(std::vector<double>(4, 2.0)));
	Beagle::Individual::Bag     lPool;
	lPool.push_back(new Beagle::Individual);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setIndividualIndex(0);
	CHECK_NOTHROW(lOp.breed(lPool, lChild, lContext));
	CHECK(lCount.getWrappedValue() == 0);

	lPool[0]->setFitness(new Beagle::EC::FitnessSimple(1.0));
	Beagle::Object::Handle lAlpha = lRegister["es.adapt.alpha"];
	Beagle::castHandleT<Beagle::Double>(lAlpha)->getWrappedValue() = 1.5;
	CHECK_THROWS_AS(lOp.breed(lPool, lChild, lContext), Beagle::ValidationException);
	Beagle::castHandleT<Beagle::Double>(lAlpha)->getWrappedValue() = 0.0;
	CHECK_THROWS_AS(lOp.breed(lPool, lChild, lContext), Beagle::ValidationException);
}

TEST_CASE("SA-ES PairVector read refuses content after the pairs, and accepts white space before a slash")
{
	// [ES-SAES] Reading stopped silently at the first character other than '/'
	// after a pair, ignoring the rest of the content.
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	auto lRead = [&](const std::string& inXML) {
		std::istringstream       lISS(inXML);
		Beagle::XML::Document    lDocument(lISS);
		Beagle::SAES::PairVector lVector;
		lVector.readWithContext(lDocument.getFirstDataTag(), lContext);
		return lVector;
	};
	CHECK_THROWS_AS(lRead("<Genotype>(1,2)x(3,4)</Genotype>"), Beagle::IOException);
	CHECK_THROWS_AS(lRead("<Genotype>(1,2)/(3,4)/</Genotype>"), Beagle::IOException);
	const Beagle::SAES::PairVector lVector = lRead("<Genotype>(1,2) / (3,4) </Genotype>");
	REQUIRE(lVector.size() == 2);
	CHECK(lVector[1].mValue == 3.0);
	CHECK(lVector[1].mStrategy == 4.0);
}

TEST_CASE("SA-ES operators check the vector size and the quasi-random dimensionality in every build")
{
	// [ES-SAES] saes.init.vectorsize = 0 threw in Debug builds only;
	// MutationQROp and InitializationQROp checked the QuasiRandom dimensionality
	// with a Debug assert, and Release read past the quasi-random point.
	SUBCASE("vector size 0")
	{
		Beagle::System::Handle         lSystem = makeSAESSystem(0);
		Beagle::SAES::InitializationOp lInit;
		lSystem->registerComponentParams();
		lInit.registerParams(*lSystem);
		Beagle::Object::Handle lFileName = lSystem->getRegister()["lg.file.name"];
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
		Beagle::Object::Handle lConsoleLevel = lSystem->getRegister()["lg.console.level"];
		Beagle::castHandleT<Beagle::UInt>(lConsoleLevel)->setWrappedValue(0);
		lSystem->initComponents();
		Beagle::Context lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual lIndividual;
		CHECK_THROWS_AS(lInit.initIndividual(lIndividual, lContext), Beagle::ValidationException);
	}
	SUBCASE("genotype longer than the quasi-random dimensionality")
	{
		Beagle::System::Handle           lSystem = makeSAESSystem(2);
		Beagle::SAES::InitializationQROp lInit;
		Beagle::SAES::MutationQROp       lMutation;
		lSystem->registerComponentParams();
		lInit.registerParams(*lSystem);
		lMutation.registerParams(*lSystem);
		Beagle::Object::Handle lFileName = lSystem->getRegister()["lg.file.name"];
		Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
		Beagle::Object::Handle lConsoleLevel = lSystem->getRegister()["lg.console.level"];
		Beagle::castHandleT<Beagle::UInt>(lConsoleLevel)->setWrappedValue(0);
		lSystem->initComponents();
		lMutation.init(*lSystem);
		Beagle::Context lContext;
		lContext.setSystemHandle(lSystem);
		Beagle::Individual::Handle lIndividual = makePairIndividual({{1, 1}, {1, 1}, {1, 1}, {1, 1}}, 1.0);
		CHECK_THROWS_AS(lMutation.mutate(*lIndividual, lContext), Beagle::RunTimeException);
	}
}

namespace
{

// Value of ec.elite.keepsize after a MuCommaLambdaOp registers its parameters
// in inSystem, then after a configuration file sets it to inConfValue when
// inConfValue is not empty.
unsigned int keepSizeAfter(Beagle::System& ioSystem, const std::string& inConfValue)
{
	Beagle::EC::MuCommaLambdaOp lOp;
	lOp.registerParams(ioSystem);
	Beagle::Register& lRegister = ioSystem.getRegister();
	if(!inConfValue.empty()) {
		std::istringstream    lStream("<?xml version=\"1.0\"?><Register><Entry key=\"ec.elite.keepsize\">" +
		                              inConfValue + "</Entry></Register>");
		Beagle::XML::Document lDocument(lStream);
		lRegister.read(lDocument.getFirstDataTag());
	}
	return Beagle::castHandleT<Beagle::UInt>(lRegister["ec.elite.keepsize"])->getWrappedValue();
}

} // namespace

TEST_CASE("SA-ES comma selection keeps no parent by default; a configuration can still set ec.elite.keepsize")
{
	// [Ruling D2] With SAES::Package the default of ec.elite.keepsize is 0, the
	// plain (mu,lambda) selection of the SA-ES reference; it was the 1 of
	// EC::MuCommaLambdaOp, which kept the best parent.
	{
		Beagle::System::Handle lSystem = makeSAESSystem(2);
		CHECK(keepSizeAfter(*lSystem, "") == 0);
		CHECK(lSystem->getRegister().getDescription("ec.elite.keepsize").mDefaultValue == "0");
	}
	{
		Beagle::System::Handle lSystem = makeSAESSystem(2);
		CHECK(keepSizeAfter(*lSystem, "1") == 1);
	}
	{
		// Without the SA-ES package, MuCommaLambdaOp keeps its default of 1.
		Beagle::System::Handle lSystem = new Beagle::System;
		CHECK(keepSizeAfter(*lSystem, "") == 1);
	}
	{
		// The package default applies to every operator of the system, whatever
		// the order: a GenerationalOp registered first also gets 0.
		Beagle::System::Handle     lSystem = makeSAESSystem(2);
		Beagle::EC::GenerationalOp lGenerational;
		lGenerational.registerParams(*lSystem);
		CHECK(keepSizeAfter(*lSystem, "") == 0);
	}
}
