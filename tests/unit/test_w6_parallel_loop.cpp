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

// Beagle::ParallelLoop and the block scopes of Beagle::ThreadIndex (4.1.0, wave 6,
// group C): a loop split in static blocks runs in a team of threads or block
// after block on the calling thread, and each block sees the same thread
// number, team size and randomizer in both ways.

#include "doctest.h"

#include "Beagle/EC.hpp"

#include <omp.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace
{

// What iteration k saw: its block's number, the library's thread number and
// team size, whether it was in a parallel region, and the OS thread that ran it.
struct Seen
{
	unsigned int mBlock = 99;
	unsigned int mCurrent = 99;
	unsigned int mTeam = 0;
	bool         mParallel = false;
	bool         mInBlock = false;
	unsigned int mResolved = 99;
	int          mOmpThread = -1;
};

std::vector<Seen> runLoop(Beagle::ParallelLoop::Site& ioSite, Beagle::ParallelLoop::Mode inMode, int inCount, unsigned int inTeam)
{
	std::vector<Seen> lSeen(inCount);
	Beagle::ParallelLoop::runStatic(ioSite, inMode, inCount, inTeam, [&](int k, unsigned int t) {
		lSeen[k].mBlock = t;
		lSeen[k].mCurrent = Beagle::ThreadIndex::current();
		lSeen[k].mTeam = Beagle::ThreadIndex::teamSize();
		lSeen[k].mParallel = Beagle::ThreadIndex::inParallel();
		lSeen[k].mInBlock = Beagle::ThreadIndex::inBlock();
		lSeen[k].mResolved = Beagle::ThreadIndex::resolve(Beagle::ThreadIndex::None);
		lSeen[k].mOmpThread = omp_get_thread_num(); }, nullptr);
	return lSeen;
}

Beagle::System::Handle makeSystem(const std::vector<std::string>& inExtraArgs)
{
	std::vector<std::string> lArgs = {"test_w6_parallel_loop", "-OBlg.console.level=0", "-OBlg.file.name="};
	lArgs.insert(lArgs.end(), inExtraArgs.begin(), inExtraArgs.end());
	std::vector<char*> lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::EC::Package);
	lSystem->initialize(int(lArgs.size()), &lArgv[0]);
	return lSystem;
}

} // namespace

TEST_CASE("ParallelLoop::getStaticBlock splits as schedule(static) does")
{
	// 10 iterations over 4 threads: [0,3), [3,6), [6,8), [8,10).
	const int lExpected[4][2] = {{0, 3}, {3, 6}, {6, 8}, {8, 10}};
	for(int t = 0; t < 4; ++t) {
		int lBegin = -1;
		int lEnd = -1;
		Beagle::ParallelLoop::getStaticBlock(10, 4, t, lBegin, lEnd);
		CHECK(lBegin == lExpected[t][0]);
		CHECK(lEnd == lExpected[t][1]);
	}
	// Fewer iterations than threads: the last blocks are empty.
	int lBegin = -1;
	int lEnd = -1;
	Beagle::ParallelLoop::getStaticBlock(2, 4, 3, lBegin, lEnd);
	CHECK(lBegin == lEnd);
}

TEST_CASE("ParallelLoop runs the same blocks serially and in parallel, with the same thread numbers")
{
	Beagle::ParallelLoop::Site lSite;
	const std::vector<Seen>    lSerial = runLoop(lSite, Beagle::ParallelLoop::eAlways, 10, 4);
	const std::vector<Seen>    lParallel = runLoop(lSite, Beagle::ParallelLoop::eNever, 10, 4);
	const unsigned int         lBlocks[10] = {0, 0, 0, 1, 1, 1, 2, 2, 3, 3};
	for(int k = 0; k < 10; ++k) {
		CAPTURE(k);
		CHECK(lSerial[k].mBlock == lBlocks[k]);
		CHECK(lParallel[k].mBlock == lBlocks[k]);
		CHECK(lSerial[k].mCurrent == lBlocks[k]);
		CHECK(lParallel[k].mCurrent == lBlocks[k]);
		CHECK(lSerial[k].mTeam == 4);
		CHECK(lParallel[k].mTeam == 4);
		// inParallel() keeps its runtime meaning: no other thread runs during a
		// serial block. inBlock() tells the scheduler that a block runs.
		CHECK_FALSE(lSerial[k].mParallel);
		CHECK(lParallel[k].mParallel);
		CHECK(lSerial[k].mInBlock);
		CHECK_FALSE(lParallel[k].mInBlock);
		// Serially, everything ran on the calling thread, outside any team, and an
		// unbound index resolves to the runtime's number.
		CHECK(lSerial[k].mOmpThread == 0);
		CHECK(lParallel[k].mOmpThread == int(lBlocks[k]));
		CHECK(lSerial[k].mResolved == 0);
		CHECK(lParallel[k].mResolved == lBlocks[k]);
	}
	// The scopes are closed after the loop.
	CHECK(Beagle::ThreadIndex::current() == 0);
	CHECK(Beagle::ThreadIndex::teamSize() == 1);
	CHECK_FALSE(Beagle::ThreadIndex::inParallel());
	CHECK_FALSE(Beagle::ThreadIndex::inBlock());
}

TEST_CASE("ParallelLoop gives every block its enter and leave calls in both ways")
{
	for(Beagle::ParallelLoop::Mode lMode : {Beagle::ParallelLoop::eAlways, Beagle::ParallelLoop::eNever}) {
		Beagle::ParallelLoop::Site lSite;
		std::vector<int>           lEnter(5, 0);
		std::vector<int>           lLeave(5, 0);
		std::vector<int>           lItems(5, 0);
		// 3 iterations over 5 threads: blocks 3 and 4 are empty.
		Beagle::ParallelLoop::runStatic(
			lSite, lMode, 3, 5, [&](unsigned int t) { ++lEnter[t]; }, [&](int, unsigned int t) { ++lItems[t]; },
			[&](unsigned int t) { ++lLeave[t]; }, nullptr);
		CHECK(lEnter == std::vector<int>{1, 1, 1, 1, 1});
		CHECK(lLeave == std::vector<int>{1, 1, 1, 1, 1});
		CHECK(lItems == std::vector<int>{1, 1, 1, 0, 0});
	}
}

TEST_CASE("ParallelLoop runs a team of one in a region of one thread")
{
	Beagle::ParallelLoop::Site lSite;
	const std::vector<Seen>    lSeen = runLoop(lSite, Beagle::ParallelLoop::eAuto, 3, 1);
	for(const Seen& lItem : lSeen) {
		CHECK(lItem.mBlock == 0);
		CHECK(lItem.mCurrent == 0);
		CHECK(lItem.mTeam == 1);
		CHECK_FALSE(lItem.mParallel);
	}
}

TEST_CASE("A serial block gives a nested region one thread, as a parallel team does")
{
	const int                  lSavedThreads = omp_get_max_threads();
	Beagle::ParallelLoop::Site lSite;
	std::vector<int>           lNestedTeam(4, 0);
	std::vector<unsigned int>  lNestedCurrent(4, 99);
	std::vector<int>           lNestedInBlock(4, 0);
	std::vector<unsigned int>  lImplicit(4, 0);
	Beagle::ParallelLoop::runStatic(lSite, Beagle::ParallelLoop::eAlways, 4, 4, [&](int k, unsigned int) {
		lImplicit[k] = Beagle::ParallelLoop::getImplicitTeamSize();
#pragma omp parallel
		{
#pragma omp single
			{
				lNestedTeam[k] = omp_get_num_threads();
				lNestedCurrent[k] = Beagle::ThreadIndex::current();
				lNestedInBlock[k] = Beagle::ThreadIndex::inBlock() ? 1 : 0;
			}
		} }, nullptr);
	for(int k = 0; k < 4; ++k) {
		CAPTURE(k);
		CHECK(lNestedTeam[k] == 1);
		// In a region nested in thread k's block, the innermost team numbers from 0.
		CHECK(lNestedCurrent[k] == 0);
		CHECK(lNestedInBlock[k] == 1); // still inside the block's scope
		CHECK(lImplicit[k] == 1);
	}
	CHECK(omp_get_max_threads() == lSavedThreads);
}

TEST_CASE("ParallelLoop::Site runs in parallel twice, then measures a short loop serially")
{
	if(omp_get_max_active_levels() > 1) return; // nested parallelism on: always parallel
	Beagle::ParallelLoop::Site lSite;
	// The first execution is not measured (thread-pool start), the second is.
	for(int lRun = 0; lRun < 2; ++lRun) {
		const std::vector<Seen> lParallel = runLoop(lSite, Beagle::ParallelLoop::eAuto, 8, 4);
		for(int k = 0; k < 8; ++k) CHECK(lParallel[k].mOmpThread == int(lParallel[k].mBlock));
	}
	const std::vector<Seen> lThird = runLoop(lSite, Beagle::ParallelLoop::eAuto, 8, 4);
	for(int k = 0; k < 8; ++k) {
		CHECK(lThird[k].mOmpThread == 0);
		CHECK(lThird[k].mCurrent == lThird[k].mBlock);
	}
}

TEST_CASE("ParallelLoop::Site ignores the first parallel execution")
{
	if(omp_get_max_active_levels() > 1) return;
	// A first execution slowed down by the start of the threads (1 ms per
	// iteration) must not make the serial way look faster afterwards.
	Beagle::ParallelLoop::Site lSite;
	lSite.recordParallel(0.1, 0.1, 100);
	CHECK_FALSE(lSite.chooseSerial(100, Beagle::ParallelLoop::eAuto)); // still unmeasured
	lSite.recordParallel(10e-6, 40e-6, 100); // 0.1 us per iteration in parallel
	CHECK(lSite.chooseSerial(100, Beagle::ParallelLoop::eAuto)); // serial probe
	lSite.recordSerial(40e-6, 100);                               // 0.4 us per iteration serially
	unsigned int lSerialRuns = 0;
	for(int i = 0; i < 10; ++i)
		if(lSite.chooseSerial(100, Beagle::ParallelLoop::eAuto)) ++lSerialRuns;
	// Parallel is kept; serial is retried at the 4th execution only.
	CHECK(lSerialRuns == 1);
}

TEST_CASE("ParallelLoop::Site never probes a long loop serially")
{
	Beagle::ParallelLoop::Site lSite;
	// A parallel execution whose work is 1 ms per iteration.
	lSite.recordParallel(0.01, 0.04, 40); // first execution, not measured
	lSite.recordParallel(0.01, 0.04, 40);
	CHECK_FALSE(lSite.chooseSerial(40, Beagle::ParallelLoop::eAuto));
	// A short one is probed.
	Beagle::ParallelLoop::Site lShort;
	lShort.recordParallel(20e-6, 40e-6, 40);
	lShort.recordParallel(20e-6, 40e-6, 40);
	CHECK(lShort.chooseSerial(40, Beagle::ParallelLoop::eAuto));
	// The forced modes win over the measurements.
	CHECK(lSite.chooseSerial(40, Beagle::ParallelLoop::eAlways));
	CHECK_FALSE(lShort.chooseSerial(40, Beagle::ParallelLoop::eNever));
}

TEST_CASE("ParallelLoop::Site keeps the faster way and tries the other one again")
{
	if(omp_get_max_active_levels() > 1) return;
	Beagle::ParallelLoop::Site lSite;
	lSite.recordParallel(100e-6, 200e-6, 100); // first execution, not measured
	lSite.recordParallel(100e-6, 200e-6, 100); // 1 us per iteration in parallel
	lSite.recordSerial(20e-6, 100);           // 0.2 us per iteration serially
	unsigned int lParallelRuns = 0;
	for(int i = 0; i < 200; ++i)
		if(!lSite.chooseSerial(100, Beagle::ParallelLoop::eAuto)) ++lParallelRuns;
	// Serial is faster; parallel is tried after 4, 8, 16, 32, then every 64
	// executions: at the 4th, 12th, 28th, 60th, 124th and 188th.
	CHECK(lParallelRuns == 6);
	Beagle::ParallelLoop::Site lSlowSerial;
	lSlowSerial.recordParallel(20e-6, 60e-6, 100);
	lSlowSerial.recordParallel(20e-6, 60e-6, 100);
	lSlowSerial.recordSerial(60e-6, 100);
	unsigned int lSerialRuns = 0;
	for(int i = 0; i < 200; ++i)
		if(lSlowSerial.chooseSerial(100, Beagle::ParallelLoop::eAuto)) ++lSerialRuns;
	CHECK(lSerialRuns == 6);
}

#if defined(BEAGLE_USE_OMP_R)
TEST_CASE("ec.omp.serial selects the mode and refuses other values")
{
	{
		Beagle::System::Handle lSystem = makeSystem({});
		Beagle::OpenMP::Handle lOpenMP = Beagle::castHandleT<Beagle::OpenMP>(lSystem->getComponent("OpenMP"));
		CHECK(lOpenMP->getSerialMode() == Beagle::ParallelLoop::eAuto);
	}
	{
		Beagle::System::Handle lSystem = makeSystem({"-OBec.omp.serial=never"});
		Beagle::OpenMP::Handle lOpenMP = Beagle::castHandleT<Beagle::OpenMP>(lSystem->getComponent("OpenMP"));
		CHECK(lOpenMP->getSerialMode() == Beagle::ParallelLoop::eNever);
	}
	{
		Beagle::System::Handle lSystem = makeSystem({"-OBec.omp.serial=always"});
		Beagle::OpenMP::Handle lOpenMP = Beagle::castHandleT<Beagle::OpenMP>(lSystem->getComponent("OpenMP"));
		CHECK(lOpenMP->getSerialMode() == Beagle::ParallelLoop::eAlways);
	}
	CHECK_THROWS_AS(makeSystem({"-OBec.omp.serial=sometimes"}), Beagle::ValidationException);
}

TEST_CASE("A serial evaluation loop uses randomizer t and context t in block t")
{
	// Each evaluation draws from System::getRandomizer(): the draws of a serial
	// and of a parallel execution are the same, individual by individual.
	std::map<std::string, std::vector<double>> lDraws;
	for(const std::string lMode : {"always", "never"}) {
		Beagle::System::Handle lSystem = makeSystem({"-OBec.omp.threads=4", "-OBec.rand.seed=5", "-OBec.omp.serial=" + lMode});
		struct DrawEvalOp : public Beagle::EvaluationOp
		{
			DrawEvalOp() :
				Beagle::EvaluationOp("DrawEvalOp")
			{ }
			Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context& ioContext) override
			{
				mDraws[ioContext.getIndividualIndex()] = ioContext.getSystem().getRandomizer().rollUniform();
				mIndices[ioContext.getIndividualIndex()] = ioContext.getThreadIndex();
				return new Beagle::EC::FitnessSimple(1.0);
			}
			std::vector<double>       mDraws = std::vector<double>(10, -1.0);
			std::vector<unsigned int> mIndices = std::vector<unsigned int>(10, 99);
		};
		DrawEvalOp           lOp;
		Beagle::Deme::Handle lDeme = new Beagle::Deme;
		for(unsigned int i = 0; i < 10; ++i) lDeme->push_back(new Beagle::Individual);
		Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
		lVivarium->push_back(lDeme);
		Beagle::Context::Handle lContext = new Beagle::Context;
		lContext->setSystemHandle(lSystem);
		lContext->setVivariumHandle(lVivarium);
		lContext->setDemeHandle(lDeme);
		lContext->setGeneration(1);
		lOp.registerParams(*lSystem);
		lOp.init(*lSystem);
		lOp.operate(*lDeme, *lContext);
		CHECK(lOp.mIndices == std::vector<unsigned int>{0, 0, 0, 1, 1, 1, 2, 2, 3, 3});
		lDraws[lMode] = lOp.mDraws;
	}
	CHECK(lDraws["always"] == lDraws["never"]);
}

TEST_CASE("The loops use at most ec.omp.threads threads when omp_set_num_threads() was raised after init()")
{
	// Contexts and randomizers are prepared for ec.omp.threads (4) threads; a
	// program that sets a larger runtime count afterwards made the 4.0.0 loops
	// index past them. The team is now clamped, and the split is that of 4 threads.
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeSystem({"-OBec.omp.threads=4", "-OBec.rand.seed=5"});
	omp_set_num_threads(8);
	struct IndexEvalOp : public Beagle::EvaluationOp
	{
		IndexEvalOp() :
			Beagle::EvaluationOp("IndexEvalOp")
		{ }
		Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context& ioContext) override
		{
			mIndices[ioContext.getIndividualIndex()] = ioContext.getThreadIndex();
			ioContext.getSystem().getRandomizer().rollUniform();
			return new Beagle::EC::FitnessSimple(1.0);
		}
		std::vector<unsigned int> mIndices = std::vector<unsigned int>(10, 99);
	};
	struct IndexMutationOp : public Beagle::EC::MutationOp
	{
		IndexMutationOp() :
			Beagle::EC::MutationOp("test.mut.prob", "IndexMutationOp")
		{ }
		bool mutate(Beagle::Individual&, Beagle::Context& ioContext) override
		{
			mIndices[ioContext.getIndividualIndex()] = ioContext.getThreadIndex();
			return false;
		}
		std::vector<unsigned int> mIndices = std::vector<unsigned int>(10, 99);
	};
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < 10; ++i) lDeme->push_back(new Beagle::Individual);
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(lDeme);
	Beagle::Context::Handle lContext = new Beagle::Context;
	lContext->setSystemHandle(lSystem);
	lContext->setVivariumHandle(lVivarium);
	lContext->setDemeHandle(lDeme);
	lContext->setGeneration(1);
	IndexEvalOp lEval;
	lEval.registerParams(*lSystem);
	lEval.init(*lSystem);
	lEval.operate(*lDeme, *lContext);
	IndexMutationOp lMutation;
	lMutation.registerParams(*lSystem);
	Beagle::Object::Handle lProba = lSystem->getRegister()["test.mut.prob"];
	Beagle::castHandleT<Beagle::Double>(lProba)->getWrappedValue() = 1.0;
	lMutation.operate(*lDeme, *lContext);
	omp_set_num_threads(lSavedThreads);
	const std::vector<unsigned int> lExpected = {0, 0, 0, 1, 1, 1, 2, 2, 3, 3};
	CHECK(lEval.mIndices == lExpected);
	CHECK(lMutation.mIndices == lExpected);
}
#endif // BEAGLE_USE_OMP_R

#if defined(BEAGLE_USE_OMP_NR)
TEST_CASE("DYNAMIC: the regions use at most the thread count of init() when omp_set_num_threads() was raised")
{
	// The randomizers are made for omp_get_max_threads() at init(); a larger count
	// set afterwards made a region's threads ask for randomizers that do not exist.
	const int              lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeSystem({"-OBec.rand.seed=5"});
	Beagle::OpenMP::Handle lOpenMP = Beagle::castHandleT<Beagle::OpenMP>(lSystem->getComponent("OpenMP"));
	const unsigned int     lInitThreads = lOpenMP->getMaxNumThreads();
	omp_set_num_threads(int(2 * lInitThreads + 1));
	CHECK(lOpenMP->getMaxNumThreads() == lInitThreads);
	struct DrawEvalOp : public Beagle::EvaluationOp
	{
		DrawEvalOp() :
			Beagle::EvaluationOp("DrawEvalOp")
		{ }
		Beagle::Fitness::Handle evaluate(Beagle::Individual&, Beagle::Context& ioContext) override
		{
			ioContext.getSystem().getRandomizer().rollUniform();
			return new Beagle::EC::FitnessSimple(1.0);
		}
	};
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < 40; ++i) lDeme->push_back(new Beagle::Individual);
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(lDeme);
	Beagle::Context::Handle lContext = new Beagle::Context;
	lContext->setSystemHandle(lSystem);
	lContext->setVivariumHandle(lVivarium);
	lContext->setDemeHandle(lDeme);
	lContext->setGeneration(1);
	DrawEvalOp lOp;
	lOp.registerParams(*lSystem);
	lOp.init(*lSystem);
	CHECK_NOTHROW(lOp.operate(*lDeme, *lContext));
	omp_set_num_threads(lSavedThreads);
	CHECK(lOpenMP->getMaxNumThreads() == std::min(lInitThreads, (unsigned int)lSavedThreads));
}
#endif // BEAGLE_USE_OMP_NR
