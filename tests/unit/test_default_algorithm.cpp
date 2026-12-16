// Default algorithms (the "Algorithm" concept of a package): the operator
// sets they give the evolver when no configuration file sets them.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/ES.hpp"
#include "Beagle/SAES.hpp"

#include <string>
#include <vector>

namespace {

// An evaluation operator that is never called: the algorithms only need the
// "EvaluationOp" concept to name one.
class NullEvalOp : public Beagle::EvaluationOp
{
public:
	typedef Beagle::AllocatorT<NullEvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	NullEvalOp() : Beagle::EvaluationOp("NullEvalOp") { }
	Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context&) override
	{
		return new Beagle::EC::FitnessSimple(0.0);
	}
};

// Names of the main-loop operators set by the system's default algorithm.
std::vector<std::string> mainLoopNames(Beagle::System& ioSystem)
{
	Beagle::Factory& lFactory = ioSystem.getFactory();
	lFactory.insertAllocator("NullEvalOp", new NullEvalOp::Alloc);
	lFactory.setConcept("EvaluationOp", "NullEvalOp");
	Beagle::Algorithm::Handle lAlgo =
	    Beagle::castHandleT<Beagle::Algorithm>(lFactory.getConceptAllocator("Algorithm")->allocate());
	Beagle::Evolver::Handle lEvolver = new Beagle::Evolver;
	lAlgo->configure(*lEvolver, ioSystem);
	std::vector<std::string> lNames;
	for(unsigned int i = 0; i < lEvolver->getMainLoopSet().size(); ++i) {
		lNames.push_back(lEvolver->getMainLoopSet()[i]->getName());
	}
	return lNames;
}

}

TEST_CASE("The ES default algorithm breeds with MuPlusLambdaOp")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::FltVec::Package(2));
	lSystem->addPackage(new Beagle::ES::Package);
	const std::vector<std::string> lNames = mainLoopNames(*lSystem);
	const std::vector<std::string> lExpected =
	    {"MuPlusLambdaOp", "MigrationRingOp", "StatsCalcFitnessSimpleOp", "TermMaxGenOp", "MilestoneWriteOp"};
	CHECK(lNames == lExpected);
}

TEST_CASE("The SAES default algorithm breeds with MuCommaLambdaOp")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::SAES::Package(2));
	const std::vector<std::string> lNames = mainLoopNames(*lSystem);
	const std::vector<std::string> lExpected =
	    {"MuCommaLambdaOp", "MigrationRingOp", "StatsCalcFitnessSimpleOp", "TermMaxGenOp", "MilestoneWriteOp"};
	CHECK(lNames == lExpected);
}
