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

// EC operators: defects found by the Phase 10 documentation pass and fixed in
// PR D (ledger tags EC-1 to EC-3). Each case failed before its fix.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/EMO.hpp"
#include "Beagle/BitStr.hpp"

#include <algorithm>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{

// A system with the Core and EC packages (and History if asked), initialized,
// that logs nothing.
Beagle::System::Handle makeQuietSystem(bool inWithHistory = false)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	if(inWithHistory) lSystem->addComponent(new Beagle::History);
	lSystem->addPackage(new Beagle::Package);
	lSystem->addPackage(new Beagle::EC::Package);
	std::vector<std::string> lStore = {"test_ec_fixes", "-OBlg.console.level=0", "-OBlg.file.name="};
	std::vector<char*>       lArgv;
	for(std::string& lArg : lStore) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	lSystem->initialize((int)lStore.size(), lArgv.data());
	std::cout.rdbuf(lOldBuf);
	return lSystem;
}

// A deme of individuals with the given simple (maximised) fitness values,
// followed by inSizeWithoutFitness individuals with no fitness.
Beagle::Deme::Handle makeDeme(const std::vector<double>& inFitness, unsigned int inSizeWithoutFitness = 0)
{
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(double lValue : inFitness) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EC::FitnessSimple(lValue));
		lDeme->push_back(lIndividual);
	}
	for(unsigned int i = 0; i < inSizeWithoutFitness; ++i) lDeme->push_back(new Beagle::Individual);
	return lDeme;
}

// A context on one deme of a vivarium.
Beagle::Context::Handle makeContext(Beagle::System::Handle   inSystem,
                                    Beagle::Vivarium::Handle inVivarium,
                                    unsigned int             inDemeIndex)
{
	Beagle::Context::Handle lContext = new Beagle::Context;
	lContext->setSystemHandle(inSystem);
	lContext->setVivariumHandle(inVivarium);
	lContext->setDemeHandle((*inVivarium)[inDemeIndex]);
	lContext->setDemeIndex(inDemeIndex);
	lContext->setGeneration(1);
	return lContext;
}

// A context on the only deme of a new vivarium.
Beagle::Context::Handle makeContext(Beagle::System::Handle inSystem, Beagle::Deme::Handle inDeme)
{
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(inDeme);
	return makeContext(inSystem, lVivarium, 0);
}

// The register entry of a key, cast to its type.
template <class T>
typename T::Handle entry(Beagle::System& ioSystem, const std::string& inKey)
{
	Beagle::Object::Handle lEntry = ioSystem.getRegister()[inKey];
	return Beagle::castHandleT<T>(lEntry);
}

// The message of the Beagle exception thrown by a call, or "" if none is thrown.
template <class F>
std::string messageOf(F inCall)
{
	try {
		inCall();
	} catch(Beagle::Exception& inException) {
		return inException.getMessage();
	}
	return "";
}

} // namespace

// ==== evalmultiple

namespace
{

// An evaluation of groups whose every case gives each individual the fitness 1,
// and whose combination adds the fitnesses.
class CountingGroupOp : public Beagle::EC::EvaluationMultipleOp
{
public:
	CountingGroupOp(unsigned int inIndisPerCase, unsigned int inIndisPerGroup) :
		Beagle::EC::EvaluationMultipleOp(inIndisPerCase, inIndisPerGroup)
	{ }
	void combineFitnesses(Beagle::Fitness::Handle ioFitness, const Beagle::Fitness::Handle inOther) const override
	{
		Beagle::EC::FitnessSimple::Handle lFitness = Beagle::castHandleT<Beagle::EC::FitnessSimple>(ioFitness);
		lFitness->setValue(lFitness->getValue() + Beagle::castHandleT<Beagle::EC::FitnessSimple>(inOther)->getValue());
	}
	Beagle::Fitness::Bag::Handle evaluateCase(Beagle::Individual::Bag& ioIndividuals, Beagle::Context::Bag&) override
	{
		Beagle::Fitness::Bag::Handle lFitnesses = new Beagle::Fitness::Bag;
		for(unsigned int i = 0; i < ioIndividuals.size(); ++i) lFitnesses->push_back(new Beagle::EC::FitnessSimple(1.0));
		return lFitnesses;
	}
};

} // namespace

TEST_CASE("EvaluationMultipleOp counts the individuals evaluated, not the padding")
{
	// Three individuals in groups of two: the last group is padded with one
	// individual already evaluated, which was counted too (4 instead of 3).
	Beagle::System::Handle lSystem = makeQuietSystem();
	CountingGroupOp        lOp(1, 2);
	lOp.registerParams(*lSystem);
	entry<Beagle::UInt>(*lSystem, "ec.hof.vivasize")->getWrappedValue() = 0;
	entry<Beagle::UInt>(*lSystem, "ec.hof.demesize")->getWrappedValue() = 0;
	Beagle::Deme::Handle    lDeme = makeDeme({}, 3);
	Beagle::Context::Handle lContext = makeContext(lSystem, lDeme);
	lOp.operate(*lDeme, *lContext);
	CHECK(lContext->getProcessedDeme() == 3);
	CHECK(lContext->getTotalProcessedVivarium() == 3);
}

TEST_CASE("EvaluationMultipleOp stops with a message when its group size is 0")
{
	// The default constructor sets a group size of 0, and operate() then
	// indexed an empty group (SIGSEGV).
	Beagle::System::Handle lSystem = makeQuietSystem();
	CountingGroupOp        lOp(0, 0);
	lOp.registerParams(*lSystem);
	Beagle::Deme::Handle    lDeme = makeDeme({}, 2);
	Beagle::Context::Handle lContext = makeContext(lSystem, lDeme);
	CHECK_THROWS_AS(lOp.operate(*lDeme, *lContext), Beagle::RunTimeException);
	CountingGroupOp lCaseTooLarge(3, 2);
	lCaseTooLarge.registerParams(*lSystem);
	CHECK_THROWS_AS(lCaseTooLarge.operate(*lDeme, *lContext), Beagle::RunTimeException);
}

TEST_CASE("EvaluationMultipleOp::breed names the method, then the class, in its message")
{
	CountingGroupOp         lOp(1, 1);
	Beagle::Individual::Bag lPool;
	Beagle::Context         lContext;
	const std::string       lMessage = messageOf([&]() { lOp.breed(lPool, NULL, lContext); });
	CHECK(lMessage.find("Method 'breed' of class 'EvaluationMultipleOp'") == 0);
}

// ==== adaptbreed

namespace
{

// A breeder that returns a new individual with the given fitness (none if
// negative) and names the first individual of the pool as its parent.
class FixedChildOp : public Beagle::BreederOp
{
public:
	explicit FixedChildOp(double inFitness) :
		Beagle::BreederOp("FixedChildOp"),
		mFitness(inFitness)
	{ }
	Beagle::Individual::Handle breed(Beagle::Individual::Bag&, const Beagle::BreederNode::Handle&, Beagle::Context& ioContext) override
	{
		ioContext.setIndividualIndex(0);
		Beagle::Individual::Handle lChild = new Beagle::Individual;
		if(mFitness >= 0.0) lChild->setFitness(new Beagle::EC::FitnessSimple(mFitness));
		return lChild;
	}
	double getBreedingProba(const Beagle::BreederNode::Handle&) override
	{
		return 0.5;
	}
	void operate(Beagle::Deme&, Beagle::Context&) override
	{ }

private:
	double mFitness;
};

// Two FixedChildOp siblings, the first child of an AdaptBreedingProbaOp.
Beagle::BreederNode::Handle twoChildren(double inFitness)
{
	Beagle::BreederNode::Handle lFirst = new Beagle::BreederNode(new FixedChildOp(inFitness));
	lFirst->setNextSibling(new Beagle::BreederNode(new FixedChildOp(inFitness)));
	return lFirst;
}

} // namespace

TEST_CASE("AdaptBreedingProbaOp chooses the last branch when the draw exceeds the probabilities")
{
	// Probabilities that sum to less than 1 (as rounding can leave them): a
	// draw above the sum chose no branch and dereferenced a null individual.
	Beagle::System::Handle           lSystem = makeQuietSystem();
	Beagle::EC::AdaptBreedingProbaOp lOp;
	lOp.registerParams(*lSystem);
	*entry<Beagle::DoubleArray>(*lSystem, "ec.adaptbreed.proba") = Beagle::DoubleArray(2, 0.01);
	*entry<Beagle::UIntArray>(*lSystem, "ec.adaptbreed.successcount") = Beagle::UIntArray(2, 0);
	*entry<Beagle::UIntArray>(*lSystem, "ec.adaptbreed.varcount") = Beagle::UIntArray(2, 0);
	Beagle::Deme::Handle        lDeme = makeDeme({1.0});
	Beagle::Context::Handle     lContext = makeContext(lSystem, lDeme);
	Beagle::BreederNode::Handle lChildren = twoChildren(2.0);
	for(unsigned int i = 0; i < 5; ++i) {
		Beagle::Individual::Handle lChild = lOp.breed(*lDeme, lChildren, *lContext);
		CHECK(lChild.getPointer() != nullptr);
	}
	CHECK((*entry<Beagle::UIntArray>(*lSystem, "ec.adaptbreed.varcount"))[1] > 0);
}

TEST_CASE("AdaptBreedingProbaOp counts an offspring with no fitness as no success")
{
	// The offspring's fitness was dereferenced without a check (SIGSEGV).
	Beagle::System::Handle           lSystem = makeQuietSystem();
	Beagle::EC::AdaptBreedingProbaOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::Deme::Handle        lDeme = makeDeme({1.0});
	Beagle::Context::Handle     lContext = makeContext(lSystem, lDeme);
	Beagle::BreederNode::Handle lChildren = twoChildren(-1.0);
	lOp.breed(*lDeme, lChildren, *lContext);
	const Beagle::UIntArray& lSuccess = *entry<Beagle::UIntArray>(*lSystem, "ec.adaptbreed.successcount");
	const Beagle::UIntArray& lVariations = *entry<Beagle::UIntArray>(*lSystem, "ec.adaptbreed.varcount");
	REQUIRE(lVariations.size() == 2);
	CHECK(lVariations[0] + lVariations[1] == 1);
	CHECK(lSuccess[0] + lSuccess[1] == 0);
}

TEST_CASE("AdaptBreedingProbaOp starts the counters when only ec.adaptbreed.proba is given")
{
	// Probabilities given in a configuration file without the two counters
	// left them empty, and breed() indexed them out of range.
	Beagle::System::Handle           lSystem = makeQuietSystem();
	Beagle::EC::AdaptBreedingProbaOp lOp;
	lOp.registerParams(*lSystem);
	*entry<Beagle::DoubleArray>(*lSystem, "ec.adaptbreed.proba") = Beagle::DoubleArray(2, 0.5);
	Beagle::Deme::Handle        lDeme = makeDeme({1.0});
	Beagle::Context::Handle     lContext = makeContext(lSystem, lDeme);
	Beagle::BreederNode::Handle lChildren = twoChildren(2.0);
	lOp.breed(*lDeme, lChildren, *lContext);
	const Beagle::UIntArray& lSuccess = *entry<Beagle::UIntArray>(*lSystem, "ec.adaptbreed.successcount");
	const Beagle::UIntArray& lVariations = *entry<Beagle::UIntArray>(*lSystem, "ec.adaptbreed.varcount");
	REQUIRE(lVariations.size() == 2);
	REQUIRE(lSuccess.size() == 2);
	CHECK(lVariations[0] + lVariations[1] == 1);
	CHECK(lSuccess[0] + lSuccess[1] == 1);

	// One probability per branch is required.
	*entry<Beagle::DoubleArray>(*lSystem, "ec.adaptbreed.proba") = Beagle::DoubleArray(3, 1.0 / 3.0);
	CHECK(messageOf([&]() { lOp.breed(*lDeme, lChildren, *lContext); }).find("ec.adaptbreed.proba") != std::string::npos);
}

// ==== decimate

TEST_CASE("DecimateOp refuses a negative ratio other than -1")
{
	// ceil(-0.5 * 4) converted to unsigned int is undefined behaviour.
	Beagle::System::Handle lSystem = makeQuietSystem();
	Beagle::EC::DecimateOp lOp;
	lOp.registerParams(*lSystem);
	entry<Beagle::Float>(*lSystem, "ec.decimation.ratio")->getWrappedValue() = -0.5f;
	Beagle::Deme::Handle    lDeme = makeDeme({1.0, 2.0, 3.0, 4.0});
	Beagle::Context::Handle lContext = makeContext(lSystem, lDeme);
	CHECK_THROWS_AS(lOp.operate(*lDeme, *lContext), Beagle::ValidationException);
	CHECK(lDeme->size() == 4);
}

TEST_CASE("DecimateOp needs an ec.pop.size entry for the deme in every build")
{
	// The deme index was checked against ec.pop.size by a Debug-only assertion;
	// a Release build read past the array.
	Beagle::System::Handle lSystem = makeQuietSystem();
	Beagle::EC::DecimateOp lOp;
	lOp.registerParams(*lSystem);
	*entry<Beagle::UIntArray>(*lSystem, "ec.pop.size") = Beagle::UIntArray(1, 2);
	for(float lRatio : {-1.0f, 0.5f}) {
		INFO(lRatio);
		entry<Beagle::Float>(*lSystem, "ec.decimation.ratio")->getWrappedValue() = lRatio;
		Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
		lVivarium->push_back(makeDeme({1.0, 2.0, 3.0, 4.0}));
		lVivarium->push_back(makeDeme({1.0, 2.0, 3.0, 4.0}));
		Beagle::Context::Handle lContext = makeContext(lSystem, lVivarium, 1);
		CHECK(messageOf([&]() { lOp.operate(*(*lVivarium)[1], *lContext); }).find("The parameter ec.pop.size is invalid") == 0);
		CHECK((*lVivarium)[1]->size() == 4);
	}
}

// ==== hfc

TEST_CASE("HierarchicalFairCompetitionOp needs an ec.pop.size entry for the deme in every build")
{
	// More demes than ec.pop.size entries: the deme index was used in ec.pop.size
	// and in the threshold table without a check. An empty ec.pop.size was a
	// Debug-only assertion, and the threshold table was resized to 2^32 - 1.
	Beagle::System::Handle                    lSystem = makeQuietSystem();
	Beagle::EC::HierarchicalFairCompetitionOp lOp;
	lOp.registerParams(*lSystem);
	*entry<Beagle::UIntArray>(*lSystem, "ec.pop.size") = Beagle::UIntArray(2, 4);
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	for(unsigned int i = 0; i < 3; ++i) lVivarium->push_back(makeDeme({1.0, 2.0, 3.0, 4.0}));
	Beagle::Context::Handle lContext = makeContext(lSystem, lVivarium, 2);
	CHECK(messageOf([&]() { lOp.operate(*(*lVivarium)[2], *lContext); }).find("The parameter ec.pop.size is invalid") == 0);

	*entry<Beagle::UIntArray>(*lSystem, "ec.pop.size") = Beagle::UIntArray();
	Beagle::Context::Handle lContext0 = makeContext(lSystem, lVivarium, 0);
	CHECK(messageOf([&]() { lOp.operate(*(*lVivarium)[0], *lContext0); }).find("The parameter ec.pop.size is invalid") == 0);
}

TEST_CASE("HierarchicalFairCompetitionOp refuses a percentile outside [0, 1)")
{
	// A negative percentile made the threshold index larger than the deme and
	// the heap pops ran past its beginning; 1 or more was a Debug-only assertion.
	Beagle::System::Handle                    lSystem = makeQuietSystem();
	Beagle::EC::HierarchicalFairCompetitionOp lOp;
	lOp.registerParams(*lSystem);
	*entry<Beagle::UIntArray>(*lSystem, "ec.pop.size") = Beagle::UIntArray(2, 4);
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(makeDeme({1.0, 2.0, 3.0, 4.0}));
	lVivarium->push_back(makeDeme({5.0, 6.0, 7.0, 8.0}));
	Beagle::Context::Handle lContext = makeContext(lSystem, lVivarium, 1);
	for(float lPercentile : {-1.0f, 1.0f}) {
		INFO(lPercentile);
		entry<Beagle::Float>(*lSystem, "ec.hfc.percentile")->getWrappedValue() = lPercentile;
		CHECK(messageOf([&]() { lOp.operate(*(*lVivarium)[1], *lContext); }).find("ec.hfc.percentile") != std::string::npos);
	}
}

TEST_CASE("HierarchicalFairCompetitionOp writes its thresholds and reads them back (ruling B3)")
{
	// The thresholds stayed in the operator only: a milestone lost them, and the
	// first HFC generation after a restart had no emigration, unlike the
	// uninterrupted run.
	Beagle::System::Handle                    lSystem = makeQuietSystem();
	Beagle::EC::HierarchicalFairCompetitionOp lOp;
	lOp.registerParams(*lSystem);
	*entry<Beagle::UIntArray>(*lSystem, "ec.pop.size") = Beagle::UIntArray(3, 4);
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(makeDeme({1.0, 2.0, 3.0, 4.0}));
	lVivarium->push_back(makeDeme({5.0, 6.0, 7.0, 8.0}));
	lVivarium->push_back(makeDeme({9.0, 10.0, 11.0, 12.0}));
	// Deme 1 computes its threshold; deme 2 does not run, so its threshold stays unknown.
	Beagle::Context::Handle lContext = makeContext(lSystem, lVivarium, 1);
	lOp.operate(*(*lVivarium)[1], *lContext);

	std::ostringstream lWritten;
	{
		Beagle::XML::Streamer lStreamer(lWritten);
		lOp.write(lStreamer, false);
	}
	INFO(lWritten.str());
	// The streamer ends the document with a newline.
	CHECK(lWritten.str() ==
	      "<HierarchicalFairCompetitionOp><FitnessThresholds>"
	      "<Fitness type=\"FitnessSimple\" valid=\"yes\">7</Fitness><NullHandle/>"
	      "</FitnessThresholds></HierarchicalFairCompetitionOp>\n");

	std::istringstream                        lStream(lWritten.str());
	Beagle::XML::Document                     lDocument(lStream);
	Beagle::EC::HierarchicalFairCompetitionOp lRead;
	lRead.readWithSystem(lDocument.getFirstDataTag(), *lSystem);
	std::ostringstream lRewritten;
	{
		Beagle::XML::Streamer lStreamer(lRewritten);
		lRead.write(lStreamer, false);
	}
	CHECK(lRewritten.str() == lWritten.str());

	// The thresholds read are used: deme 0 sends its individual at or above 7
	// (five individuals, one emigrant, so no refill, which needs a breeder
	// tree). Without the threshold, the trim to four would drop 1 and keep 9.
	lRead.registerParams(*lSystem);
	(*lVivarium)[0] = makeDeme({1.0, 9.0, 3.0, 4.0, 2.0});
	Beagle::Context::Handle lContext0 = makeContext(lSystem, lVivarium, 0);
	lRead.operate(*(*lVivarium)[0], *lContext0);
	std::multiset<double> lValues;
	for(unsigned int i = 0; i < (*lVivarium)[0]->size(); ++i)
		lValues.insert(Beagle::castHandleT<Beagle::EC::FitnessSimple>((*(*lVivarium)[0])[i]->getFitness())->getValue());
	CHECK(lValues == std::multiset<double>{1.0, 2.0, 3.0, 4.0});
}

TEST_CASE("HierarchicalFairCompetitionOp refuses an unknown threshold fitness type")
{
	Beagle::System::Handle                    lSystem = makeQuietSystem();
	Beagle::EC::HierarchicalFairCompetitionOp lOp;
	std::istringstream                        lStream(
		"<HierarchicalFairCompetitionOp><FitnessThresholds>"
		"<Fitness type=\"NoSuchFitness\" valid=\"yes\">8</Fitness>"
		"</FitnessThresholds></HierarchicalFairCompetitionOp>");
	Beagle::XML::Document lDocument(lStream);
	CHECK_THROWS_AS(lOp.readWithSystem(lDocument.getFirstDataTag(), *lSystem), Beagle::IOException);
}

// ==== mucomma

namespace
{

// A breeder that returns a new individual with a valid fitness.
class EvaluatedChildOp : public Beagle::BreederOp
{
public:
	EvaluatedChildOp() :
		Beagle::BreederOp("EvaluatedChildOp")
	{ }
	Beagle::Individual::Handle breed(Beagle::Individual::Bag&, const Beagle::BreederNode::Handle&, Beagle::Context&) override
	{
		Beagle::Individual::Handle lChild = new Beagle::Individual;
		lChild->setFitness(new Beagle::EC::FitnessSimple(1.0));
		return lChild;
	}
	double getBreedingProba(const Beagle::BreederNode::Handle&) override
	{
		return 1.0;
	}
	void operate(Beagle::Deme&, Beagle::Context&) override
	{ }
};

} // namespace

TEST_CASE("MuCommaLambdaOp runs with no elitism and a ratio of 1")
{
	// Lambda then equals mu, and a Debug build stopped on an assertion that
	// required more offspring than parents.
	Beagle::System::Handle      lSystem = makeQuietSystem();
	Beagle::EC::MuCommaLambdaOp lOp;
	lOp.registerParams(*lSystem);
	lOp.setRootNode(new Beagle::BreederNode(new EvaluatedChildOp));
	entry<Beagle::UInt>(*lSystem, "ec.elite.keepsize")->getWrappedValue() = 0;
	entry<Beagle::Float>(*lSystem, "ec.mulambda.ratio")->getWrappedValue() = 1.0f;
	Beagle::Deme::Handle    lDeme = makeDeme({3.0, 4.0});
	Beagle::Context::Handle lContext = makeContext(lSystem, lDeme);
	CHECK_NOTHROW(lOp.operate(*lDeme, *lContext));
	CHECK(lDeme->size() == 2);
}

// ==== ifthenelse

namespace
{

// An operator that counts its calls.
class CountOp : public Beagle::Operator
{
public:
	explicit CountOp(unsigned int& ioCount) :
		Beagle::Operator("CountOp"),
		mCount(ioCount)
	{ }
	void operate(Beagle::Deme&, Beagle::Context&) override
	{
		++mCount;
	}

private:
	unsigned int& mCount;
};

} // namespace

TEST_CASE("IfThenElseOp compares the parameter's value, not its text")
{
	// The register entry was compared as written (17 digits for a Double), so
	// value="0.1" never matched a parameter set to 0.1.
	Beagle::System::Handle lSystem = makeQuietSystem();
	lSystem->getRegister().insertEntry("test.ifthenelse", new Beagle::Double(0.1),
	                                   Beagle::Register::Description("Test", "Double", "0.1", "Test value."));
	unsigned int             lPositive = 0, lNegative = 0;
	Beagle::EC::IfThenElseOp lOp("test.ifthenelse", "0.1");
	lOp.insertPositiveOp(new CountOp(lPositive));
	lOp.insertNegativeOp(new CountOp(lNegative));
	Beagle::Deme::Handle    lDeme = makeDeme({1.0});
	Beagle::Context::Handle lContext = makeContext(lSystem, lDeme);
	lOp.operate(*lDeme, *lContext);
	CHECK(lPositive == 1);
	CHECK(lNegative == 0);

	Beagle::EC::IfThenElseOp lOther("test.ifthenelse", "0.2");
	lOther.insertPositiveOp(new CountOp(lPositive));
	lOther.insertNegativeOp(new CountOp(lNegative));
	lOther.operate(*lDeme, *lContext);
	CHECK(lPositive == 1);
	CHECK(lNegative == 1);

	// A value that the parameter's type cannot read is an error, not a silent
	// negative branch.
	Beagle::EC::IfThenElseOp lInvalid("test.ifthenelse", "abc");
	CHECK(messageOf([&]() { lInvalid.operate(*lDeme, *lContext); }).find("test.ifthenelse") != std::string::npos);
}

// ==== historyflush

TEST_CASE("HistoryFlushOp gives new history IDs to every deme when it flushes once per generation")
{
	// With ms.write.perdeme off, the flush at the last deme gave new IDs to that
	// deme only; tracing an individual of another deme then threw.
	Beagle::System::Handle     lSystem = makeQuietSystem(true);
	Beagle::EC::HistoryFlushOp lOp;
	lOp.registerParams(*lSystem);
	*entry<Beagle::UIntArray>(*lSystem, "ec.pop.size") = Beagle::UIntArray(2, 2);
	entry<Beagle::UInt>(*lSystem, "ms.write.interval")->getWrappedValue() = 1;
	Beagle::History::Handle lHistory =
		Beagle::castHandleT<Beagle::History>(lSystem->getComponent("History"));
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(makeDeme({1.0, 2.0}));
	lVivarium->push_back(makeDeme({3.0, 4.0}));
	for(unsigned int i = 0; i < lVivarium->size(); ++i) {
		for(unsigned int j = 0; j < (*lVivarium)[i]->size(); ++j) lHistory->allocateID(*(*(*lVivarium)[i])[j]);
	}
	Beagle::Context::Handle lLast = makeContext(lSystem, lVivarium, 1);
	lOp.operate(*(*lVivarium)[1], *lLast);
	Beagle::Context::Handle lFirst = makeContext(lSystem, lVivarium, 0);
	CHECK_NOTHROW(lHistory->trace(*lFirst, std::vector<Beagle::HistoryID>(), (*(*lVivarium)[0])[0], "TestOp", "test"));
}

// ==== termcast

TEST_CASE("TermMaxFitnessOp and TermMinFitnessOp need a simple fitness")
{
	// The fitness was cast without a check in Release builds: a multi-objective
	// fitness was read as a simple one.
	Beagle::System::Handle       lSystem = makeQuietSystem();
	Beagle::EC::TermMaxFitnessOp lMax;
	Beagle::EC::TermMinFitnessOp lMin;
	lMax.registerParams(*lSystem);
	lMin.registerParams(*lSystem);
	Beagle::Deme::Handle       lDeme = new Beagle::Deme;
	Beagle::Individual::Handle lIndividual = new Beagle::Individual;
	lIndividual->setFitness(new Beagle::EMO::FitnessMultiObj(2, 1.0));
	lDeme->push_back(lIndividual);
	Beagle::Context::Handle lContext = makeContext(lSystem, lDeme);
	CHECK(messageOf([&]() { lMax.terminate(*lDeme, *lContext); }).find("FitnessSimple") != std::string::npos);
	CHECK(messageOf([&]() { lMin.terminate(*lDeme, *lContext); }).find("FitnessSimple") != std::string::npos);

	// An individual with no fitness has not reached the target.
	(*lDeme)[0] = new Beagle::Individual;
	CHECK_FALSE(lMax.terminate(*lDeme, *lContext));
	CHECK_FALSE(lMin.terminate(*lDeme, *lContext));
}

TEST_CASE("StatsCalcFitnessSimpleOp needs a simple fitness")
{
	Beagle::Deme lDeme;
	for(unsigned int i = 0; i < 3; ++i) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EMO::FitnessMultiObj(2, 1.0));
		lDeme.push_back(lIndividual);
	}
	Beagle::Context                      lContext;
	Beagle::Stats                        lStats;
	Beagle::EC::StatsCalcFitnessSimpleOp lOp;
	CHECK(messageOf([&]() { lOp.calculateStatsDeme(lStats, lDeme, lContext); }).find("FitnessSimple") != std::string::npos);
	lDeme.resize(1);
	CHECK(messageOf([&]() { lOp.calculateStatsDeme(lStats, lDeme, lContext); }).find("FitnessSimple") != std::string::npos);
	lDeme[0] = new Beagle::Individual;
	CHECK(messageOf([&]() { lOp.calculateStatsDeme(lStats, lDeme, lContext); }).find("FitnessSimple") != std::string::npos);
}

// ==== selectempty

TEST_CASE("Selection operators stop with a message on an empty pool")
{
	// SelectBestOp, SelectWorstOp and SelectFirstOp divided by the pool size
	// (SIGFPE), and their selectOneIndividual(), like SelectRandomOp's,
	// returned index 0 of an empty pool.
	Beagle::System::Handle lSystem = makeQuietSystem();
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::Individual::Bag   lPool;
	std::vector<unsigned int> lSelections;

	Beagle::EC::SelectBestOp   lBest;
	Beagle::EC::SelectWorstOp  lWorst;
	Beagle::EC::SelectFirstOp  lFirst;
	Beagle::EC::SelectRandomOp lRandom;
	for(Beagle::EC::SelectionOp* lOp : std::vector<Beagle::EC::SelectionOp*>{&lBest, &lWorst, &lFirst, &lRandom}) {
		INFO(lOp->getName());
		CHECK_THROWS_AS(lOp->selectOneIndividual(lPool, lContext), Beagle::RunTimeException);
		CHECK_THROWS_AS(lOp->selectManyIndividuals(2, lPool, lContext, lSelections), Beagle::RunTimeException);
		// Selecting nobody from an empty pool is not an error.
		CHECK_NOTHROW(lOp->selectManyIndividuals(0, lPool, lContext, lSelections));
		CHECK(lSelections.empty());
	}
}

// ==== roulette

TEST_CASE("SelectRouletteOp refuses a negative fitness in every build")
{
	// Only a Debug build checked the weights; a Release build drew from a
	// roulette with a negative slice.
	Beagle::System::Handle lSystem = makeQuietSystem();
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::Deme::Handle         lPool = makeDeme({2.0, -1.0, 3.0});
	Beagle::EC::SelectRouletteOp lOp;
	std::vector<unsigned int>    lSelections;
	CHECK_THROWS_AS(lOp.selectOneIndividual(*lPool, lContext), Beagle::RunTimeException);
	CHECK_THROWS_AS(lOp.selectManyIndividuals(2, *lPool, lContext, lSelections), Beagle::RunTimeException);
}

TEST_CASE("SelectRouletteOp refuses a missing or non-simple fitness in every build")
{
	// The fitness was cast to FitnessSimple without a check: a NULL fitness was
	// dereferenced, and another type was read as a FitnessSimple.
	Beagle::System::Handle lSystem = makeQuietSystem();
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::EC::SelectRouletteOp lOp;
	std::vector<unsigned int>    lSelections;
	{
		Beagle::Deme::Handle lPool = makeDeme({2.0, 3.0}, 1);
		INFO("NULL fitness");
		CHECK(messageOf([&]() { lOp.selectOneIndividual(*lPool, lContext); }).find("3rd individual of the pool has no fitness") != std::string::npos);
		CHECK_THROWS_AS(lOp.selectManyIndividuals(2, *lPool, lContext, lSelections), Beagle::RunTimeException);
	}
	{
		Beagle::Deme::Handle lPool = makeDeme({2.0, 3.0});
		(*lPool)[1]->setFitness(new Beagle::EMO::FitnessMultiObj(2, 1.0));
		INFO("multiobjective fitness");
		CHECK(messageOf([&]() { lOp.selectOneIndividual(*lPool, lContext); }).find("2nd individual of the pool has a fitness of type FitnessMultiObj") != std::string::npos);
		CHECK_THROWS_AS(lOp.selectManyIndividuals(2, *lPool, lContext, lSelections), Beagle::RunTimeException);
	}
}

// ==== statsviva

TEST_CASE("StatsCalcFitnessSimpleOp takes the vivarium maximum and minimum from non-empty demes")
{
	// An empty first deme (statistics 0) gave a maximum of 0 to a vivarium of
	// negative fitnesses.
	Beagle::Vivarium lVivarium;
	{
		Beagle::Deme::Handle  lDeme = new Beagle::Deme;
		Beagle::Stats::Handle lStats = new Beagle::Stats("", 0, 0, true);
		lStats->push_back(Beagle::Measure("fitness", 0.0, 0.0, 0.0, 0.0));
		lDeme->addMember(lStats);
		lVivarium.push_back(lDeme);
	}
	{
		Beagle::Deme::Handle  lDeme = new Beagle::Deme;
		Beagle::Stats::Handle lStats = new Beagle::Stats("", 0, 2, true);
		lStats->push_back(Beagle::Measure("fitness", -2.0, 1.0, -1.0, -3.0));
		lDeme->addMember(lStats);
		lVivarium.push_back(lDeme);
	}
	Beagle::Context                      lContext;
	Beagle::Stats                        lStats;
	Beagle::EC::StatsCalcFitnessSimpleOp lOp;
	lOp.calculateStatsVivarium(lStats, lVivarium, lContext);
	REQUIRE(lStats.size() == 1);
	CHECK(lStats[0].mMax == -1.0);
	CHECK(lStats[0].mMin == -3.0);
}

// ==== oversize

TEST_CASE("OversizeOp with ratio -1 needs an ec.pop.size entry for the deme")
{
	// The deme index was used in ec.pop.size without a check.
	Beagle::System::Handle lSystem = makeQuietSystem();
	Beagle::EC::OversizeOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::EC::SelectRandomOp::Handle lSelect = new Beagle::EC::SelectRandomOp;
	lSelect->registerParams(*lSystem);
	lOp.setRootNode(new Beagle::BreederNode(lSelect));
	entry<Beagle::Float>(*lSystem, "ec.oversize.ratio")->getWrappedValue() = -1.0f;
	// The deme sizes are registered by other operators; one size for two demes.
	lSystem->getRegister().insertEntry("ec.pop.size", new Beagle::UIntArray(1, 4),
	                                   Beagle::Register::Description("Sizes", "UIntArray", "100", "Deme sizes."));
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(makeDeme({1.0, 2.0}));
	lVivarium->push_back(makeDeme({1.0, 2.0}));
	Beagle::Context::Handle lContext = makeContext(lSystem, lVivarium, 1);
	CHECK(messageOf([&]() { lOp.operate(*(*lVivarium)[1], *lContext); }).find("The parameter ec.pop.size is invalid") == 0);
}

// ==== onecommaadapt

TEST_CASE("OneCommaLambdaAdaptedOp refuses an adaptation factor outside (0, 1)")
{
	// A factor of 0 divided lambda by 0 and converted infinity to unsigned int.
	Beagle::System::Handle              lSystem = makeQuietSystem();
	Beagle::EC::OneCommaLambdaAdaptedOp lOp;
	lOp.registerParams(*lSystem);
	for(float lFactor : {0.0f, -0.5f, 1.5f}) {
		INFO(lFactor);
		entry<Beagle::Float>(*lSystem, "ec.1cladp.adaptfactor")->getWrappedValue() = lFactor;
		CHECK(messageOf([&]() { lOp.init(*lSystem); }).find("ec.1cladp.adaptfactor") != std::string::npos);
	}
	entry<Beagle::Float>(*lSystem, "ec.1cladp.adaptfactor")->getWrappedValue() = 0.9f;
	CHECK(messageOf([&]() { lOp.init(*lSystem); }) == "");
}

TEST_CASE("OneCommaLambdaAdaptedOp refuses a lambda bound or value of 0 in every build")
{
	// lambda >= 1 was a Debug-only assertion: with ec.1cladp.minlambda=0, lambda
	// could fall to 0, no child was bred and the deme's individual became NULL.
	Beagle::System::Handle              lSystem = makeQuietSystem();
	Beagle::EC::OneCommaLambdaAdaptedOp lOp;
	lOp.registerParams(*lSystem);
	entry<Beagle::UInt>(*lSystem, "ec.1cladp.minlambda")->getWrappedValue() = 0;
	CHECK(messageOf([&]() { lOp.init(*lSystem); }).find("ec.1cladp.minlambda") != std::string::npos);
	entry<Beagle::UInt>(*lSystem, "ec.1cladp.minlambda")->getWrappedValue() = 2;
	CHECK(messageOf([&]() { lOp.init(*lSystem); }) == "");

	// A value of 0 read from a milestone (generation > 1 keeps it).
	entry<Beagle::UInt>(*lSystem, "ec.1cladp.lambda")->getWrappedValue() = 0;
	Beagle::Deme::Handle    lDeme = makeDeme({1.0});
	Beagle::Context::Handle lContext = makeContext(lSystem, lDeme);
	lContext->setGeneration(2);
	CHECK(messageOf([&]() { lOp.operate(*lDeme, *lContext); }).find("ec.1cladp.lambda") != std::string::npos);
	CHECK(((*lDeme)[0] != NULL));
}

// ==== cx2p

TEST_CASE("CrossoverTwoPointsOpT draws its segment over all the genotypes (ruling B7)")
{
	// With several genotypes, both cuts fell in one genotype chosen by length, so
	// a segment never spanned two genotypes and, unlike the one-point crossover,
	// the genotypes between the cuts were never exchanged. The cuts are now drawn
	// on the concatenation of the genotypes, as with one genotype: each segment
	// [c1, c2) with 1 <= c1 < c2 <= N is possible.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(2));
	std::vector<std::string> lStore = {"test_ec_fixes", "-OBlg.console.level=0", "-OBlg.file.name=", "-OBec.rand.seed=3"};
	std::vector<char*>       lArgv;
	for(std::string& lArg : lStore) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);
	lSystem->initialize((int)lStore.size(), lArgv.data());
	Beagle::EC::CrossoverTwoPointsOpT<Beagle::BitStr::BitString> lOp("test.cx2p.prob", "TestCx2p");
	lOp.registerParams(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	const unsigned int                              lNbGenotypes = 3, lLength = 2, lTotal = lNbGenotypes * lLength;
	std::set<std::pair<unsigned int, unsigned int>> lSegments;
	for(unsigned int lTrial = 0; lTrial < 300; ++lTrial) {
		Beagle::Individual lIndiv1, lIndiv2;
		for(unsigned int g = 0; g < lNbGenotypes; ++g) {
			lIndiv1.push_back(new Beagle::BitStr::BitString(lLength, false));
			lIndiv2.push_back(new Beagle::BitStr::BitString(lLength, true));
		}
		REQUIRE(lOp.mate(lIndiv1, lContext, lIndiv2, lContext));
		// Positions of the concatenation that the first individual received.
		std::vector<bool> lBits1, lBits2;
		for(unsigned int g = 0; g < lNbGenotypes; ++g) {
			const Beagle::BitStr::BitString& lGenotype1 = Beagle::castObjectT<const Beagle::BitStr::BitString&>(*lIndiv1[g]);
			const Beagle::BitStr::BitString& lGenotype2 = Beagle::castObjectT<const Beagle::BitStr::BitString&>(*lIndiv2[g]);
			for(unsigned int i = 0; i < lLength; ++i) {
				lBits1.push_back(lGenotype1[i]);
				lBits2.push_back(lGenotype2[i]);
			}
		}
		unsigned int lFirst = lTotal, lEnd = 0;
		for(unsigned int i = 0; i < lTotal; ++i) {
			CHECK(lBits1[i] != lBits2[i]);
			if(lBits1[i]) {
				lFirst = std::min(lFirst, i);
				lEnd = i + 1;
			}
		}
		REQUIRE(lFirst < lEnd);
		for(unsigned int i = lFirst; i < lEnd; ++i) CHECK(lBits1[i]);
		CHECK(lFirst >= 1);
		lSegments.insert(std::make_pair(lFirst, lEnd));
	}
	// Every segment of the N = 6 positions: N (N - 1) / 2 = 15 (3 before).
	CHECK(lSegments.size() == lTotal * (lTotal - 1) / 2);
}

namespace
{

// Console output of TermMaxGenOp::terminate(), called twice at generation 0
// with ec.term.maxgen = 0, by an evolver whose main-loop set holds that
// operator and, when inWithOther, a TermMaxFitnessOp.
std::string maxGenZeroLog(bool inWithOther)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	Beagle::EC::TermMaxGenOp::Handle lMaxGen = new Beagle::EC::TermMaxGenOp;
	Beagle::Evolver::Handle          lEvolver = new Beagle::Evolver;
	lEvolver->getMainLoopSet().push_back(lMaxGen);
	if(inWithOther) lEvolver->getMainLoopSet().push_back(new Beagle::EC::TermMaxFitnessOp);
	lSystem->registerComponentParams();
	lMaxGen->registerParams(*lSystem);
	Beagle::Register&      lRegister = lSystem->getRegister();
	Beagle::Object::Handle lMaxGenValue = lRegister["ec.term.maxgen"];
	Beagle::castHandleT<Beagle::UInt>(lMaxGenValue)->setWrappedValue(0);
	Beagle::Object::Handle lFile = lRegister["lg.file.name"];
	Beagle::castHandleT<Beagle::String>(lFile)->setWrappedValue("");
	Beagle::Object::Handle lLevel = lRegister["lg.console.level"];
	Beagle::castHandleT<Beagle::UInt>(lLevel)->setWrappedValue(Beagle::Logger::eBasic);
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(new Beagle::Deme);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setEvolverHandle(lEvolver);
	lContext.setVivariumHandle(lVivarium);
	lContext.setDemeHandle((*lVivarium)[0]);
	lContext.setDemeIndex(0);
	lContext.setGeneration(0);
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		lSystem->initComponents();
		CHECK(lMaxGen->terminate(*(*lVivarium)[0], lContext) == false);
		CHECK(lMaxGen->terminate(*(*lVivarium)[0], lContext) == false);
		lSystem->getLogger().terminate();
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	return lCapture.str();
}

} // namespace

TEST_CASE("TermMaxGenOp warns once when ec.term.maxgen is 0 and nothing else can stop the run")
{
	// [PR #38 point 11] ec.term.maxgen = 0 disables the criterion; with no other
	// termination operator the run never ends, silently.
	const std::string lAlone = maxGenZeroLog(false);
	size_t            lFirst = lAlone.find("ec.term.maxgen is 0");
	REQUIRE(lFirst != std::string::npos);
	CHECK(lAlone.find("ec.term.maxgen is 0", lFirst + 1) == std::string::npos);
	CHECK(maxGenZeroLog(true).find("ec.term.maxgen is 0") == std::string::npos);
}
