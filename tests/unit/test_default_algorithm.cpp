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

// Default algorithms (the "Algorithm" concept of a package): the operator
// sets they give the evolver when no configuration file sets them.

#include "doctest.h"

#include "Beagle/BitStr.hpp"
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/ES.hpp"
#include "Beagle/SAES.hpp"

#include <string>
#include <vector>

namespace
{

// An evaluation operator that is never called: the algorithms only need the
// "EvaluationOp" concept to name one.
class NullEvalOp : public Beagle::EvaluationOp
{
public:
	typedef Beagle::AllocatorT<NullEvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	NullEvalOp() :
		Beagle::EvaluationOp("NullEvalOp")
	{ }
	Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context&) override
	{
		return new Beagle::EC::FitnessSimple(0.0);
	}
};

// Names of the main-loop operators set by the system's default algorithm.
// A non-empty inAlgorithm replaces the "Algorithm" concept first.
std::vector<std::string> mainLoopNames(Beagle::System& ioSystem, const std::string& inAlgorithm = "")
{
	Beagle::Factory& lFactory = ioSystem.getFactory();
	lFactory.insertAllocator("NullEvalOp", new NullEvalOp::Alloc);
	lFactory.setConcept("EvaluationOp", "NullEvalOp");
	if(!inAlgorithm.empty()) {
		lFactory.setConcept("Algorithm", inAlgorithm);
	}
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

// AlgoSequential's main loop is selection, crossover, mutation, evaluation,
// then migration, statistics, termination and milestone. The generational and
// steady-state algorithms replace the first four with their breeder operator.
TEST_CASE("The EC sequential algorithm main loop")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(4));
	const std::vector<std::string> lNames = mainLoopNames(*lSystem, "AlgoSequential");
	const std::vector<std::string> lExpected =
		{"SelectTournamentOp", "BitStr-CrossoverUniformOp", "BitStr-MutationFlipBitOp", "NullEvalOp",
		 "MigrationRingOp", "StatsCalcFitnessSimpleOp", "TermMaxGenOp", "MilestoneWriteOp"};
	CHECK(lNames == lExpected);
}

TEST_CASE("The EC generational algorithm breeds with GenerationalOp")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(4));
	const std::vector<std::string> lNames = mainLoopNames(*lSystem, "AlgoGenerational");
	const std::vector<std::string> lExpected =
		{"GenerationalOp", "MigrationRingOp", "StatsCalcFitnessSimpleOp", "TermMaxGenOp", "MilestoneWriteOp"};
	CHECK(lNames == lExpected);
}

TEST_CASE("The EC steady-state algorithm breeds with SteadyStateOp")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(4));
	const std::vector<std::string> lNames = mainLoopNames(*lSystem, "AlgoSteadyState");
	const std::vector<std::string> lExpected =
		{"SteadyStateOp", "MigrationRingOp", "StatsCalcFitnessSimpleOp", "TermMaxGenOp", "MilestoneWriteOp"};
	CHECK(lNames == lExpected);
}
