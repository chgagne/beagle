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

// OpenMP builds only (issue #23). Each System owns its OpenMP component, and
// the parallel operators look it up at every call: a second System created
// after the first one is destroyed must use its own component, not a handle
// to the freed one cached by the first.

#include "doctest.h"

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/EMO.hpp"
#include "Beagle/FltVec.hpp"

#include <omp.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <unistd.h>

namespace
{

struct Observations
{
	std::set<const Beagle::Context*> mContexts;
	std::set<int>                    mThreads;
	int                              mTeamSize = 0;
	unsigned int                     mEvaluations = 0;
};

Observations* gObservations = NULL;

// The observations record the library's thread numbers (Beagle::ThreadIndex),
// not omp_get_thread_num(): since 4.1.0 a loop of the library may run its
// blocks one after the other on the calling thread (Beagle::ParallelLoop,
// ec.omp.serial), where block t reports thread t and a team of the loop's size,
// and the properties checked are those of the split among the threads.

class CountingEvalOp : public Beagle::EvaluationOp
{
	// Hold the calling thread until every thread of the team has evaluated an
	// individual, or for at most 5 seconds. With BEAGLE_OMP_MODE=DYNAMIC the
	// evaluation loop uses schedule(dynamic), and OpenMP does not promise each
	// thread an iteration: this evaluation is so short that one thread sometimes
	// took all 60 individuals before the others reached the loop (about 1 run in
	// 30 with 4 threads), and the per-thread checks below failed. A thread held
	// here takes no further iteration, so the others must take the rest. The
	// bound only matters if the team never fills, which the checks then report.
	static void waitForTeam()
	{
		const std::size_t                           lTeamSize = std::size_t(omp_get_num_threads());
		const std::chrono::steady_clock::time_point lDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
		for(;;) {
			std::size_t lSeen = 0;
#pragma omp critical(Beagle_TestOpenMP)
			lSeen = gObservations->mThreads.size();
			if((lSeen >= lTeamSize) || (std::chrono::steady_clock::now() > lDeadline)) return;
			std::this_thread::yield();
		}
	}

public:
	typedef Beagle::AllocatorT<CountingEvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	CountingEvalOp() :
		Beagle::EvaluationOp("CountingEvalOp")
	{ }
	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual, Beagle::Context& ioContext)
	{
		Beagle::BitStr::BitString::Handle lBits = Beagle::castHandleT<Beagle::BitStr::BitString>(inIndividual[0]);
		unsigned int                      lCount = 0;
		for(unsigned int i = 0; i < lBits->size(); ++i)
			if((*lBits)[i]) ++lCount;
#pragma omp critical(Beagle_TestOpenMP)
		{
			gObservations->mContexts.insert(&ioContext);
			gObservations->mThreads.insert(Beagle::ThreadIndex::current());
			gObservations->mTeamSize = int(Beagle::ThreadIndex::teamSize());
			++gObservations->mEvaluations;
		}
		waitForTeam();
		return new Beagle::EC::FitnessSimple(float(lCount));
	}
};

// One generation of onemax in a fresh System, with the given number of threads.
Observations runOneMax(unsigned int inThreads)
{
	Observations lObservations;
	gObservations = &lObservations;
#if defined(BEAGLE_USE_OMP_R)
	const std::string lThreadsArg = "-OBec.omp.threads=" + std::to_string(inThreads);
#else
	// DYNAMIC mode has no ec.omp.threads: the runtime's maximum is used.
	omp_set_num_threads(inThreads);
	const std::string lThreadsArg = "-OBec.rand.seed=1";
#endif
	std::vector<std::string> lArgs = {
		"test_openmp", lThreadsArg, "-OBec.term.maxgen=1", "-OBec.pop.size=60", "-OBlg.console.level=0", "-OBlg.file.name=", "-OBms.write.interval=0"};
	std::vector<char*> lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	{
		Beagle::System::Handle lSystem = new Beagle::System;
		lSystem->addPackage(new Beagle::BitStr::Package(20));
		lSystem->setEvaluationOp("CountingEvalOp", new CountingEvalOp::Alloc);
		Beagle::Evolver::Handle lEvolver = new Beagle::Evolver;
		lEvolver->initialize(lSystem, int(lArgv.size()), &lArgv[0]);
		Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
		lEvolver->evolve(lVivarium, lSystem);
	}
	gObservations = NULL;
	return lObservations;
}

}

TEST_CASE("Two Systems in sequence each use their own OpenMP component")
{
	const int          lSavedThreads = omp_get_max_threads();
	const Observations lA = runOneMax(2);
	const Observations lB = runOneMax(3);
	omp_set_num_threads(lSavedThreads);

	// Generation 0 and generation 1 are both evaluated.
	CHECK(lA.mEvaluations >= 60);
	CHECK(lB.mEvaluations >= 60);
	CHECK(lA.mTeamSize == 2);
	// Every thread evaluates at least one individual, in DYNAMIC mode too,
	// because CountingEvalOp::waitForTeam() holds each thread until all have.
	CHECK(lA.mThreads.size() == 2);
	CHECK(lB.mTeamSize == 3);
	CHECK(lB.mThreads.size() == 3);
	// Every thread has a context of its own. With a handle left over from the
	// first System, thread 2 would index past the two contexts of System A
	// (an assertion failure in Debug builds).
	CHECK(lA.mContexts.size() >= 2);
	CHECK(lB.mContexts.size() >= 3);
}

TEST_CASE("SelectBestOp applied to a deme under OpenMP selects every individual once")
{
	// Each thread selected its share of the deme with selectManyIndividuals(),
	// so a deterministic operator gave the best N/T individuals T times (ledger
	// EC-3), while without OpenMP it selects the best N of N: everyone once.
	const int                lSavedThreads = omp_get_max_threads();
	std::vector<std::string> lArgs = {"test_openmp", "-OBlg.console.level=0", "-OBlg.file.name="};
#if defined(BEAGLE_USE_OMP_R)
	lArgs.push_back("-OBec.omp.threads=4");
#else
	omp_set_num_threads(4);
#endif
	std::vector<char*> lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	lSystem->initialize(int(lArgs.size()), &lArgv[0]);

	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < 8; ++i) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EC::FitnessSimple(double(i)));
		lDeme->push_back(lIndividual);
	}
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(lDeme);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setVivariumHandle(lVivarium);
	lContext.setDemeHandle(lDeme);
	lContext.setDemeIndex(0);
	lContext.setGeneration(1);

	Beagle::EC::SelectBestOp lOp;
	lOp.registerParams(*lSystem);
	lOp.operate(*lDeme, lContext);
	omp_set_num_threads(lSavedThreads);

	std::multiset<double> lValues;
	for(unsigned int i = 0; i < lDeme->size(); ++i)
		lValues.insert(Beagle::castHandleT<Beagle::EC::FitnessSimple>((*lDeme)[i]->getFitness())->getValue());
	CHECK(lValues == std::multiset<double>{0., 1., 2., 3., 4., 5., 6., 7.});
}

#if defined(BEAGLE_USE_OMP_R)
// Phase 10 PR D round 2: the threads attribute of a milestone's <OpenMP>
// element was read with str2uint(): "-1" became 4294967295 and "4x" became 4.
TEST_CASE("OpenMP::readWithSystem refuses a malformed thread count")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::OpenMP::Handle lOpenMP = Beagle::castHandleT<Beagle::OpenMP>(lSystem->getComponent("OpenMP"));
	lOpenMP->registerParams(*lSystem);
	const auto readThreads = [&](const std::string& inXML) {
		std::istringstream    lStream(inXML);
		Beagle::XML::Document lDocument(lStream);
		lOpenMP->readWithSystem(lDocument.getFirstDataTag(), *lSystem);
	};
	readThreads("<OpenMP threads=\"3\"/>");
	CHECK(lOpenMP->getMaxNumThreads() == 3);
	CHECK_THROWS_AS(readThreads("<OpenMP threads=\"-1\"/>"), Beagle::IOException);
	CHECK_THROWS_AS(readThreads("<OpenMP threads=\"4x\"/>"), Beagle::IOException);
	CHECK(lOpenMP->getMaxNumThreads() == 3);
}
#endif

namespace
{

// A system with the EC package and four OpenMP threads, initialized, that logs nothing.
Beagle::System::Handle makeFourThreadSystem()
{
	std::vector<std::string> lArgs = {"test_openmp", "-OBlg.console.level=0", "-OBlg.file.name="};
#if defined(BEAGLE_USE_OMP_R)
	lArgs.push_back("-OBec.omp.threads=4");
#else
	omp_set_num_threads(4);
#endif
	std::vector<char*> lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	lSystem->initialize(int(lArgs.size()), &lArgv[0]);
	return lSystem;
}

// A context on the only deme of a new vivarium, at generation 1.
Beagle::Context::Handle makeDemeContext(Beagle::System::Handle inSystem, Beagle::Deme::Handle inDeme)
{
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(inDeme);
	Beagle::Context::Handle lContext = new Beagle::Context;
	lContext->setSystemHandle(inSystem);
	lContext->setVivariumHandle(lVivarium);
	lContext->setDemeHandle(inDeme);
	lContext->setDemeIndex(0);
	lContext->setGeneration(1);
	return lContext;
}

// A crossover that changes nothing and counts the pairs mated by each thread.
class ThreadCountingCrossoverOp : public Beagle::EC::CrossoverOp
{
public:
	ThreadCountingCrossoverOp() :
		Beagle::EC::CrossoverOp("test.cx.prob", "ThreadCountingCrossoverOp")
	{ }
	bool mate(Beagle::Individual&, Beagle::Context&, Beagle::Individual&, Beagle::Context&) override
	{
#pragma omp critical(Beagle_TestOpenMP)
		++mPairsPerThread[Beagle::ThreadIndex::current()];
		return false;
	}
	std::map<int, unsigned int> mPairsPerThread;
};

}

#if defined(BEAGLE_USE_OMP_R)
TEST_CASE("CrossoverOp under OpenMP STATIC shares the pairs among all the threads (ruling B4)")
{
	// The static chunk was the number of mates divided by the thread count, but
	// the loop runs over pairs, half as many: with 4 threads only threads 0 and 1
	// mated. The chunk is now the number of pairs divided by the thread count.
	const int                 lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle    lSystem = makeFourThreadSystem();
	ThreadCountingCrossoverOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::Object::Handle lProba = lSystem->getRegister()["test.cx.prob"];
	Beagle::castHandleT<Beagle::Double>(lProba)->getWrappedValue() = 1.0;
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < 40; ++i) lDeme->push_back(new Beagle::Individual);
	Beagle::Context::Handle lContext = makeDemeContext(lSystem, lDeme);
	lOp.operate(*lDeme, *lContext);
	omp_set_num_threads(lSavedThreads);
	CHECK(lOp.mPairsPerThread == std::map<int, unsigned int>{{0, 5}, {1, 5}, {2, 5}, {3, 5}});
}
#endif

namespace
{

// A deme whose fitness sums depend on the order of the additions: four
// quarters, one per thread under a static schedule, of large positive, small,
// large negative and small values.
Beagle::Deme::Handle makeCancellingDeme()
{
	const unsigned int   lSize = 20000;
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < lSize; ++i) {
		double lValue = 0.0;
		switch(i / (lSize / 4)) {
			case 0: lValue = 4.0e15 + i; break;
			case 1: lValue = 0.1 + 1.0e-3 * i; break;
			case 2: lValue = -4.0e15 - i; break;
			default: lValue = 1.0 / (i + 1); break;
		}
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EC::FitnessSimple(lValue));
		lDeme->push_back(lIndividual);
	}
	return lDeme;
}

}

TEST_CASE("StatsCalcFitnessSimpleOp gives the same statistics in every 4-thread run (ruling B5)")
{
	// The OpenMP reduction added the threads' partial sums in the order they
	// finished, so the last digits of the average and deviation varied between
	// identical runs. The partial sums are now added in thread order.
	const int                            lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle               lSystem = makeFourThreadSystem();
	Beagle::Deme::Handle                 lDeme = makeCancellingDeme();
	Beagle::Context::Handle              lContext = makeDemeContext(lSystem, lDeme);
	Beagle::EC::StatsCalcFitnessSimpleOp lOp;
	std::set<std::pair<double, double>>  lResults;
	for(unsigned int i = 0; i < 300; ++i) {
		Beagle::Stats lStats;
		lOp.calculateStatsDeme(lStats, *lDeme, *lContext);
		lResults.insert(std::make_pair(lStats[0].mAvg, lStats[0].mStd));
	}
	omp_set_num_threads(lSavedThreads);
	CHECK(lResults.size() == 1);
}

TEST_CASE("EMO::StatsCalcFitnessMultiObjOp gives the same statistics in every 4-thread run (ruling B5)")
{
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeFourThreadSystem();
	Beagle::Deme::Handle   lSimpleDeme = makeCancellingDeme();
	Beagle::Deme::Handle   lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < lSimpleDeme->size(); ++i) {
		const double                         lValue = Beagle::castHandleT<Beagle::EC::FitnessSimple>((*lSimpleDeme)[i]->getFitness())->getValue();
		Beagle::EMO::FitnessMultiObj::Handle lFitness = new Beagle::EMO::FitnessMultiObj(2);
		(*lFitness)[0] = lValue;
		(*lFitness)[1] = -lValue;
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(lFitness);
		lDeme->push_back(lIndividual);
	}
	Beagle::Context::Handle                 lContext = makeDemeContext(lSystem, lDeme);
	Beagle::EMO::StatsCalcFitnessMultiObjOp lOp;
	std::set<std::vector<double>>           lResults;
	for(unsigned int i = 0; i < 300; ++i) {
		Beagle::Stats lStats;
		lOp.calculateStatsDeme(lStats, *lDeme, *lContext);
		lResults.insert({lStats[0].mAvg, lStats[0].mStd, lStats[1].mAvg, lStats[1].mStd});
	}
	omp_set_num_threads(lSavedThreads);
	CHECK(lResults.size() == 1);
}

// ==== Exceptions thrown inside the OpenMP parallel regions (wave B round 2)

namespace
{

// A crossover that throws for every pair.
class ThrowingCrossoverOp : public Beagle::EC::CrossoverOp
{
public:
	ThrowingCrossoverOp() :
		Beagle::EC::CrossoverOp("test.cx.prob", "ThrowingCrossoverOp")
	{ }
	bool mate(Beagle::Individual&, Beagle::Context&, Beagle::Individual&, Beagle::Context&) override
	{
		throw Beagle_RunTimeExceptionM("mate failed");
	}
};

// A mutation that throws for the individuals 3 and 30, with their index.
class ThrowingMutationOp : public Beagle::EC::MutationOp
{
public:
	ThrowingMutationOp() :
		Beagle::EC::MutationOp("test.mut.prob", "ThrowingMutationOp")
	{ }
	bool mutate(Beagle::Individual&, Beagle::Context& ioContext) override
	{
		const unsigned int lIndex = ioContext.getIndividualIndex();
		if((lIndex == 3) || (lIndex == 30)) throw Beagle_RunTimeExceptionM("mutate " + std::to_string(lIndex));
		return false;
	}
};

// Sets a Double register entry.
void setDouble(Beagle::System& ioSystem, const std::string& inKey, double inValue)
{
	Beagle::Object::Handle lEntry = ioSystem.getRegister()[inKey];
	Beagle::castHandleT<Beagle::Double>(lEntry)->getWrappedValue() = inValue;
}

// A deme of inSize individuals with simple fitness i.
Beagle::Deme::Handle makeSimpleDeme(unsigned int inSize)
{
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < inSize; ++i) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(new Beagle::EC::FitnessSimple(double(i)));
		lDeme->push_back(lIndividual);
	}
	return lDeme;
}

}

TEST_CASE("CrossoverOp under OpenMP passes a mate() exception to the caller")
{
	// The exception left the parallel region, and the program ended in
	// std::terminate without a Beagle message.
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeFourThreadSystem();
	ThrowingCrossoverOp    lOp;
	lOp.registerParams(*lSystem);
	setDouble(*lSystem, "test.cx.prob", 1.0);
	Beagle::Deme::Handle    lDeme = makeSimpleDeme(40);
	Beagle::Context::Handle lContext = makeDemeContext(lSystem, lDeme);
	CHECK_THROWS_AS(lOp.operate(*lDeme, *lContext), Beagle::RunTimeException);
	omp_set_num_threads(lSavedThreads);
}

TEST_CASE("MutationOp under OpenMP passes the mutate() exception of the lowest index to the caller")
{
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeFourThreadSystem();
	ThrowingMutationOp     lOp;
	lOp.registerParams(*lSystem);
	setDouble(*lSystem, "test.mut.prob", 1.0);
	Beagle::Deme::Handle    lDeme = makeSimpleDeme(40);
	Beagle::Context::Handle lContext = makeDemeContext(lSystem, lDeme);
	std::string             lMessage;
	try {
		lOp.operate(*lDeme, *lContext);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	omp_set_num_threads(lSavedThreads);
	CHECK(lMessage == "mutate 3");
}

TEST_CASE("SelectionOp under OpenMP passes a selection exception to the caller")
{
	// ec.sel.tournsize=0 is refused by each thread's selectOneIndividual().
	const int                      lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle         lSystem = makeFourThreadSystem();
	Beagle::EC::SelectTournamentOp lOp;
	lOp.registerParams(*lSystem);
	Beagle::Object::Handle lSize = lSystem->getRegister()["ec.sel.tournsize"];
	Beagle::castHandleT<Beagle::UInt>(lSize)->getWrappedValue() = 0;
	Beagle::Deme::Handle    lDeme = makeSimpleDeme(40);
	Beagle::Context::Handle lContext = makeDemeContext(lSystem, lDeme);
	CHECK_THROWS_AS(lOp.operate(*lDeme, *lContext), Beagle::ValidationException);
	omp_set_num_threads(lSavedThreads);
}

TEST_CASE("EMO::StatsCalcFitnessMultiObjOp under OpenMP passes an invalid-fitness exception to the caller")
{
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeFourThreadSystem();
	Beagle::Deme::Handle   lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < 40; ++i) {
		Beagle::EMO::FitnessMultiObj::Handle lFitness = new Beagle::EMO::FitnessMultiObj(2, double(i));
		if((i == 5) || (i == 25)) lFitness->setInvalid();
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->setFitness(lFitness);
		lDeme->push_back(lIndividual);
	}
	Beagle::Context::Handle                 lContext = makeDemeContext(lSystem, lDeme);
	Beagle::EMO::StatsCalcFitnessMultiObjOp lOp;
	Beagle::Stats                           lStats;
	CHECK_THROWS_AS(lOp.calculateStatsDeme(lStats, *lDeme, *lContext), Beagle::RunTimeException);
	omp_set_num_threads(lSavedThreads);
}

// ==== Even split of the operate loops, quasi-random operators serial (4.1.0 wave 3)

#if defined(BEAGLE_USE_OMP_R)
namespace
{

// Thread that processed each item of a loop, -1 if none; each item is written by
// one thread only.
typedef std::vector<int> Owners;

// True when every item listed in inItems was processed, each thread of a team of
// inThreads processed one contiguous run of them (in the order of inItems), and
// the runs differ in length by at most one: the split of schedule(static)
// without a chunk. The 4.0.0 split, chunks of max(n / T, 1) dealt round robin,
// gave thread 0 a second chunk at the end whenever T did not divide n.
bool isEvenContiguousSplit(const Owners& inOwners, const std::vector<unsigned int>& inItems, int inThreads)
{
	std::map<int, std::vector<unsigned int>> lPositions;
	for(unsigned int k = 0; k < inItems.size(); ++k) {
		const int lOwner = inOwners[inItems[k]];
		if(lOwner < 0) return false;
		lPositions[lOwner].push_back(k);
	}
	const std::size_t lFloor = inItems.size() / inThreads;
	const std::size_t lCeil = lFloor + (((inItems.size() % inThreads) != 0) ? 1 : 0);
	for(const auto& lEntry : lPositions) {
		const std::vector<unsigned int>& lRun = lEntry.second;
		if((lRun.size() != lFloor) && (lRun.size() != lCeil)) return false;
		if(lRun.back() - lRun.front() + 1 != lRun.size()) return false;
	}
	return true;
}

// A mutation that changes nothing and records the thread of each index.
class OwnerMutationOp : public Beagle::EC::MutationOp
{
public:
	OwnerMutationOp() :
		Beagle::EC::MutationOp("test.mut.prob", "OwnerMutationOp")
	{ }
	bool mutate(Beagle::Individual&, Beagle::Context& ioContext) override
	{
		mOwners[ioContext.getIndividualIndex()] = Beagle::ThreadIndex::current();
		return false;
	}
	Owners mOwners;
};

// A crossover that changes nothing and records the thread of each first mate.
class OwnerCrossoverOp : public Beagle::EC::CrossoverOp
{
public:
	OwnerCrossoverOp() :
		Beagle::EC::CrossoverOp("test.cx.prob", "OwnerCrossoverOp")
	{ }
	bool mate(Beagle::Individual&, Beagle::Context& ioContext1, Beagle::Individual&, Beagle::Context&) override
	{
		mOwners[ioContext1.getIndividualIndex()] = Beagle::ThreadIndex::current();
		return false;
	}
	Owners mOwners;
};

// An evaluation that records the thread of each evaluated index.
class OwnerEvalOp : public Beagle::EvaluationOp
{
public:
	OwnerEvalOp() :
		Beagle::EvaluationOp("OwnerEvalOp")
	{ }
	Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context& ioContext) override
	{
		mOwners[ioContext.getIndividualIndex()] = Beagle::ThreadIndex::current();
		return new Beagle::EC::FitnessSimple(1.0);
	}
	Owners mOwners;
};

// A quasi-random Gaussian mutation whose mutate() only records the thread of
// each index and the size of its team.
class OwnerQRMutationOp : public Beagle::FltVec::MutationGaussianQROp
{
public:
	bool mutate(Beagle::Individual&, Beagle::Context& ioContext) override
	{
		mOwners[ioContext.getIndividualIndex()] = Beagle::ThreadIndex::current();
#pragma omp critical(Beagle_TestOpenMP)
		mTeamSize = std::max(mTeamSize, int(Beagle::ThreadIndex::teamSize()));
		return false;
	}
	Owners mOwners;
	int    mTeamSize = 0;
};

}

TEST_CASE("MutationOp under OpenMP STATIC splits the deme evenly in contiguous blocks")
{
	// 10 individuals, 4 threads: blocks of 3, 3, 2, 2. 4.0.0 used chunks of 2
	// dealt round robin, and thread 0 also mutated individuals 8 and 9.
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeFourThreadSystem();
	OwnerMutationOp        lOp;
	lOp.registerParams(*lSystem);
	setDouble(*lSystem, "test.mut.prob", 1.0);
	Beagle::Deme::Handle    lDeme = makeSimpleDeme(10);
	Beagle::Context::Handle lContext = makeDemeContext(lSystem, lDeme);
	lOp.mOwners.assign(10, -1);
	lOp.operate(*lDeme, *lContext);
	omp_set_num_threads(lSavedThreads);
	CHECK(isEvenContiguousSplit(lOp.mOwners, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, 4));
}

TEST_CASE("CrossoverOp under OpenMP STATIC splits the pairs evenly in contiguous blocks")
{
	// 20 individuals, 10 pairs, 4 threads: 3, 3, 2, 2 pairs. 4.0.0 used chunks
	// of 2 pairs dealt round robin, and thread 0 mated pairs 0, 1, 8 and 9. The
	// pair order is the shuffled mate list, internal to operate(), so only the
	// block sizes are checked here (on the first mates sorted by thread).
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeFourThreadSystem();
	OwnerCrossoverOp       lOp;
	lOp.registerParams(*lSystem);
	setDouble(*lSystem, "test.cx.prob", 1.0);
	Beagle::Deme::Handle    lDeme = makeSimpleDeme(20);
	Beagle::Context::Handle lContext = makeDemeContext(lSystem, lDeme);
	lOp.mOwners.assign(20, -1);
	lOp.operate(*lDeme, *lContext);
	omp_set_num_threads(lSavedThreads);
	std::vector<unsigned int> lFirstMates;
	for(unsigned int i = 0; i < 20; ++i)
		if(lOp.mOwners[i] >= 0) lFirstMates.push_back(i);
	REQUIRE(lFirstMates.size() == 10);
	std::stable_sort(lFirstMates.begin(), lFirstMates.end(),
	                 [&](unsigned int inA, unsigned int inB) { return lOp.mOwners[inA] < lOp.mOwners[inB]; });
	CHECK(isEvenContiguousSplit(lOp.mOwners, lFirstMates, 4));
}

TEST_CASE("EvaluationOp under OpenMP STATIC splits the individuals to evaluate evenly")
{
	// 10 individuals, of which the 6 whose index is not a multiple of 3 have an
	// invalid fitness: with 4 threads, blocks of 2, 2, 1 and 1 of those six.
	// 4.0.0 split the 10 indices in chunks of 2 dealt round robin, so thread 0
	// evaluated individuals 1 and 8, which are not neighbours among the six.
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeFourThreadSystem();
	OwnerEvalOp            lOp;
	lOp.registerParams(*lSystem);
	Beagle::Object::Handle lVivaSize = lSystem->getRegister()["ec.hof.vivasize"];
	Beagle::castHandleT<Beagle::UInt>(lVivaSize)->getWrappedValue() = 0;
	Beagle::Deme::Handle      lDeme = makeSimpleDeme(10);
	std::vector<unsigned int> lToEvaluate;
	for(unsigned int i = 0; i < 10; ++i) {
		if((i % 3) != 0) {
			(*lDeme)[i]->getFitness()->setInvalid();
			lToEvaluate.push_back(i);
		}
	}
	Beagle::Context::Handle lContext = makeDemeContext(lSystem, lDeme);
	lOp.mOwners.assign(10, -1);
	lOp.operate(*lDeme, *lContext);
	omp_set_num_threads(lSavedThreads);
	CHECK(lToEvaluate.size() == 6);
	CHECK(isEvenContiguousSplit(lOp.mOwners, lToEvaluate, 4));
	for(unsigned int i = 0; i < 10; i += 3) CHECK(lOp.mOwners[i] == -1);
}

TEST_CASE("A quasi-random mutation runs its operate() loop in one thread")
{
	// The quasi-random sequence is shared by the threads: in parallel, the point
	// each individual got depended on the order the threads reached the
	// critical section, and STATIC runs were not reproducible.
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeFourThreadSystem();
	OwnerQRMutationOp      lOp;
	lOp.registerParams(*lSystem);
	setDouble(*lSystem, "fltvec.mutgauss.indpb", 1.0);
	Beagle::Deme::Handle    lDeme = makeSimpleDeme(12);
	Beagle::Context::Handle lContext = makeDemeContext(lSystem, lDeme);
	lOp.mOwners.assign(12, -1);
	lOp.operate(*lDeme, *lContext);
	omp_set_num_threads(lSavedThreads);
	CHECK(lOp.mTeamSize == 1);
	CHECK(lOp.mOwners == Owners(12, 0));
}
#endif

// Shared cores among concurrent Systems (4.1.0, decision V6). In STATIC mode,
// a System holding a Beagle::ConcurrentSystemsHint of k Systems registers
// ec.omp.threads = max(1, omp_get_max_threads() / k) when OMP_NUM_THREADS is
// not set; any explicit value (environment, command line, milestone) wins.
#if defined(BEAGLE_USE_OMP_R)

namespace
{

// A component that says k Systems run at the same time.
class HintComponent : public Beagle::Component, public Beagle::ConcurrentSystemsHint
{
public:
	explicit HintComponent(unsigned int inCount) :
		Beagle::Component("TestConcurrentSystemsHint"),
		mCount(inCount)
	{ }
	virtual unsigned int getConcurrentSystems() const
	{
		return mCount;
	}
	unsigned int mCount;
};

class OneMaxEvalOp : public Beagle::EvaluationOp
{
public:
	typedef Beagle::AllocatorT<OneMaxEvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	OneMaxEvalOp() :
		Beagle::EvaluationOp("OneMaxEvalOp")
	{ }
	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual, Beagle::Context&)
	{
		Beagle::BitStr::BitString::Handle lBits = Beagle::castHandleT<Beagle::BitStr::BitString>(inIndividual[0]);
		unsigned int                      lCount = 0;
		for(unsigned int i = 0; i < lBits->size(); ++i)
			if((*lBits)[i]) ++lCount;
		return new Beagle::EC::FitnessSimple(float(lCount));
	}
};

// omp_get_max_threads() that threadsWithHint() sets before each run: the
// OpenMP::init() of every System calls omp_set_num_threads() in this thread.
int gMaxThreads = 0;

// Sets or unsets OMP_NUM_THREADS and the omp_get_max_threads() of the runs for
// the lifetime of the object; restores both afterwards.
class OmpEnvironment
{
public:
	OmpEnvironment(const char* inValue, int inMaxThreads) :
		mSavedMax(omp_get_max_threads()),
		mSavedGlobal(gMaxThreads)
	{
		gMaxThreads = inMaxThreads;
		const char* lOld = std::getenv("OMP_NUM_THREADS");
		mHadValue = (lOld != NULL);
		if(mHadValue) mSavedValue = lOld;
		if(inValue == NULL)
			::unsetenv("OMP_NUM_THREADS");
		else
			::setenv("OMP_NUM_THREADS", inValue, 1);
		omp_set_num_threads(inMaxThreads);
	}
	~OmpEnvironment()
	{
		if(mHadValue)
			::setenv("OMP_NUM_THREADS", mSavedValue.c_str(), 1);
		else
			::unsetenv("OMP_NUM_THREADS");
		omp_set_num_threads(mSavedMax);
		gMaxThreads = mSavedGlobal;
	}
	int         mSavedMax;
	int         mSavedGlobal;
	bool        mHadValue;
	std::string mSavedValue;
};

// Builds a onemax System (with a hint of inHint Systems if inHint is not 0),
// initializes an evolver with the arguments, evolves it if asked, and returns
// the value of ec.omp.threads after the initialization.
unsigned int threadsWithHint(unsigned int inHint, std::vector<std::string> inArgs, bool inEvolve = false)
{
	std::vector<std::string> lArgs = {"test_openmp", "-OBlg.console.level=0", "-OBlg.file.name="};
	lArgs.insert(lArgs.end(), inArgs.begin(), inArgs.end());
	std::vector<char*> lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	if(gMaxThreads > 0) omp_set_num_threads(gMaxThreads);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(20));
	lSystem->setEvaluationOp("OneMaxEvalOp", new OneMaxEvalOp::Alloc);
	if(inHint != 0) lSystem->addComponent(new HintComponent(inHint));
	Beagle::Evolver::Handle lEvolver = new Beagle::Evolver;
	lEvolver->initialize(lSystem, int(lArgv.size()), &lArgv[0]);
	const unsigned int lThreads = Beagle::castHandleT<Beagle::UInt>(lSystem->getRegister()["ec.omp.threads"])->getWrappedValue();
	if(inEvolve) {
		Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
		lEvolver->evolve(lVivarium, lSystem);
	}
	return lThreads;
}

}

TEST_CASE("V6: with OMP_NUM_THREADS unset, a hint of k Systems shares the threads")
{
	OmpEnvironment lEnv(NULL, 12);
	CHECK(threadsWithHint(3, {}) == 4);
	CHECK(threadsWithHint(2, {}) == 6);
	CHECK(threadsWithHint(5, {}) == 2);
	// Never below one thread.
	CHECK(threadsWithHint(24, {}) == 1);
}

TEST_CASE("V6: an empty OMP_NUM_THREADS counts as unset")
{
	OmpEnvironment lEnv("", 12);
	CHECK(threadsWithHint(3, {}) == 4);
}

TEST_CASE("V6: no hint, an unknown count (0) or a count of 1 leaves the default")
{
	OmpEnvironment lEnv(NULL, 12);
	CHECK(threadsWithHint(0, {}) == 12);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addComponent(new HintComponent(0));
	CHECK(Beagle::ConcurrentSystemsHint::findConcurrentSystems(*lSystem) == 0);
	CHECK(threadsWithHint(1, {}) == 12);
}

TEST_CASE("V6: with OMP_NUM_THREADS set, the hint is ignored")
{
	OmpEnvironment lEnv("12", 12);
	CHECK(threadsWithHint(3, {}) == 12);
}

TEST_CASE("V6: ec.omp.threads on the command line wins over the share")
{
	OmpEnvironment lEnv(NULL, 12);
	CHECK(threadsWithHint(3, {"-OBec.omp.threads=7"}) == 7);
}

TEST_CASE("V6: the largest hint of a System is used")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addComponent(new HintComponent(2));
	Beagle::Component::Handle lOther = new HintComponent(3);
	lOther->setName("TestConcurrentSystemsHint2");
	lSystem->addComponent(lOther);
	CHECK(Beagle::ConcurrentSystemsHint::findConcurrentSystems(*lSystem) == 3);
}

TEST_CASE("V6: a restart uses the thread count recorded in the milestone, not the share")
{
	OmpEnvironment              lEnv(NULL, 12);
	const std::filesystem::path lPrefix =
		std::filesystem::temp_directory_path() / ("beagle-test-v6-" + std::to_string(::getpid()));
	const std::string lMilestone = lPrefix.string() + ".obm";
	std::filesystem::remove(lMilestone);
	// The first run records 5 threads (the share would be 4).
	CHECK(threadsWithHint(3, {"-OBec.omp.threads=5", "-OBec.term.maxgen=1", "-OBec.pop.size=20", "-OBms.write.interval=1", "-OBms.write.compress=0", "-OBms.write.prefix=" + lPrefix.string()}, true) == 5);
	REQUIRE(std::filesystem::exists(lMilestone));
	CHECK(threadsWithHint(3, {"-OBrestart=" + lMilestone, "-OBms.write.interval=0"}) == 5);
	// A milestone written with the share restarts with it, whatever the machine.
	std::filesystem::remove(lMilestone);
	CHECK(threadsWithHint(3, {"-OBec.term.maxgen=1", "-OBec.pop.size=20", "-OBms.write.interval=1", "-OBms.write.compress=0", "-OBms.write.prefix=" + lPrefix.string()}, true) == 4);
	OmpEnvironment lOtherMachine(NULL, 6);
	CHECK(threadsWithHint(3, {"-OBrestart=" + lMilestone, "-OBms.write.interval=0"}) == 4);
	std::filesystem::remove(lMilestone);
}

#endif // BEAGLE_USE_OMP_R
