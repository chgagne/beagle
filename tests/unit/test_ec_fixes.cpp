// EC operators: defects found by the Phase 10 documentation pass and fixed in
// PR D (ledger tags EC-1 to EC-3). Each case failed before its fix.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/EMO.hpp"

#include <iostream>
#include <sstream>
#include <string>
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
