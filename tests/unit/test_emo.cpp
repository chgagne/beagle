// Multi-objective EA (Open BEAGLE 4.0, Phase 10): NSGA2Op stops with a clear
// message when the deme cannot fill the requested population, and
// ParetoFrontHOF::updateWithDeme returns whether the front changed.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/EMO.hpp"

#include <string>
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
