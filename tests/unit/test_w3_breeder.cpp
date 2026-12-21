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

// Parallel breeder mode (4.1.0 wave 3, rows R2, EC1, EC4/R5, ES-1, X1): the
// replacement strategies breed their offspring with
// ReplacementStrategyOp::breedOffspring(), which runs the breeder tree in
// parallel under OpenMP and keeps the 4.0.0 serial loop otherwise.
//
// The digests below were recorded with the serial loop of 4.0.0 (branch
// phase11-w2, OpenMP NONE, with Apple clang and with g++; nsga2 again with
// the two-objective sort of 4.1.0 W5). A NONE build, and an OpenMP build run with
// one thread or forced on the serial path, must give them exactly. With
// several threads, the offspring are bred on per-thread randomizers: the
// digests change, but two runs with one seed and thread count are identical.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/EMO.hpp"

#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
#include <omp.h>
#endif

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <unistd.h>

namespace
{

// The library's thread number of the caller (4.1.0: Beagle::ThreadIndex). In
// STATIC mode a loop may run its blocks one after the other on one OS thread
// (Beagle::ParallelLoop, ec.omp.serial); block t still reports thread t there,
// and the property checked is that the work is shared among the thread indices.
int threadNum()
{
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	return int(Beagle::ThreadIndex::current());
#else
	return 0;
#endif
}

// One evaluate() call: the thread, its rank among that thread's calls of the
// probed generation, and a copy of the individual with the fitness given.
struct Record
{
	int                        mThread;
	unsigned int               mSeq;
	Beagle::Individual::Handle mCopy;
};

// What the test operators observe during a run.
struct Probe
{
	unsigned int                         mGeneration = 0;  // generation whose evaluations are recorded (0: none)
	bool                                 mThrowOdd = false;
	bool                                 mConstantFitness = false;
	std::mutex                           mMutex;
	std::vector<Record>                  mRecords;
	std::map<int, unsigned int>          mSeq;
	std::set<int>                        mMainLoopThreads;
	std::map<unsigned int, unsigned int> mEvaluationsPerGeneration;
	Beagle::HallOfFame::Handle           mVivaHOFBefore;
	Beagle::HallOfFame::Handle           mDemeHOFBefore;
};

Probe* gProbe = nullptr;

unsigned int countOnes(const Beagle::Individual& inIndividual)
{
	const Beagle::BitStr::BitString& lBits = *dynamic_cast<const Beagle::BitStr::BitString*>(inIndividual[0].getPointer());
	unsigned int                     lCount = 0;
	for(unsigned int i = 0; i < lBits.size(); ++i)
		if(lBits[i]) ++lCount;
	return lCount;
}

// Records the call in gProbe and throws if asked; returns nothing.
void observe(const Beagle::Individual& inIndividual, Beagle::Fitness::Handle inFitness, Beagle::Context& ioContext)
{
	if(gProbe == nullptr) return;
	const unsigned int lGeneration = ioContext.getGeneration();
	unsigned int       lSeq = 0;
	{
		std::lock_guard<std::mutex> lLock(gProbe->mMutex);
		++gProbe->mEvaluationsPerGeneration[lGeneration];
		if(lGeneration > 0) gProbe->mMainLoopThreads.insert(threadNum());
		if(lGeneration != gProbe->mGeneration) return;
		lSeq = gProbe->mSeq[threadNum()]++;
		Beagle::Individual::Handle lCopy = Beagle::castHandleT<Beagle::Individual>(
			ioContext.getSystem().getFactory().getAllocator(inIndividual.getType())->allocate());
		lCopy->copy(inIndividual, ioContext.getSystem());
		lCopy->setFitness(inFitness);
		gProbe->mRecords.push_back(Record{threadNum(), lSeq, lCopy});
	}
	if(gProbe->mThrowOdd && (lSeq % 2 == 1)) {
		throw Beagle_RunTimeExceptionM("W3 thread " + std::to_string(threadNum()) + " seq " + std::to_string(lSeq));
	}
}

// Fitness = number of ones (many ties, so that the order of the
// hall-of-fame updates matters).
class W3EvalOp : public Beagle::EvaluationOp
{
public:
	typedef Beagle::AllocatorT<W3EvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	W3EvalOp() :
		Beagle::EvaluationOp("W3EvalOp")
	{ }
	Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual, Beagle::Context& ioContext) override
	{
		const bool              lConstant = (gProbe != nullptr) && gProbe->mConstantFitness;
		Beagle::Fitness::Handle lFitness = new Beagle::EC::FitnessSimple(lConstant ? 1.0 : double(countOnes(inIndividual)));
		lFitness->setValid();
		observe(inIndividual, lFitness, ioContext);
		return lFitness;
	}
};

// Two objectives: ones in the first half, zeros in the second half.
class W3MultiEvalOp : public Beagle::EvaluationOp
{
public:
	typedef Beagle::AllocatorT<W3MultiEvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	W3MultiEvalOp() :
		Beagle::EvaluationOp("W3MultiEvalOp")
	{ }
	Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual, Beagle::Context& ioContext) override
	{
		const Beagle::BitStr::BitString&     lBits = *dynamic_cast<const Beagle::BitStr::BitString*>(inIndividual[0].getPointer());
		Beagle::EMO::FitnessMultiObj::Handle lFitness = new Beagle::EMO::FitnessMultiObj(2, 0.0);
		for(unsigned int i = 0; i < lBits.size(); ++i) {
			if((i < lBits.size() / 2) && lBits[i]) (*lFitness)[0] += 1.0;
			if((i >= lBits.size() / 2) && !lBits[i]) (*lFitness)[1] += 1.0;
		}
		lFitness->setValid();
		observe(inIndividual, lFitness, ioContext);
		return lFitness;
	}
};

#if !defined(W3_BASE_RECORD)
// W3EvalOp with the hall-of-fame filter of the parallel breeding turned off
// (4.1.0 wave 6): every offspring is recorded and replayed, as in 4.1.0 W3.
class W3NoFilterEvalOp : public W3EvalOp
{
public:
	typedef Beagle::AllocatorT<W3NoFilterEvalOp, W3EvalOp::Alloc> Alloc;
	W3NoFilterEvalOp()
	{
		setName("W3NoFilterEvalOp");
	}

protected:
	bool isHallOfFameUpdateFilterable() const override
	{
		return false;
	}
};

// A tournament selection that declares itself unsafe for parallel breeding.
class W3UnsafeSelectOp : public Beagle::EC::SelectTournamentOp
{
public:
	typedef Beagle::AllocatorT<W3UnsafeSelectOp, Beagle::EC::SelectTournamentOp::Alloc> Alloc;
	W3UnsafeSelectOp() :
		Beagle::EC::SelectTournamentOp("ec.repro.prob", "W3UnsafeSelectOp")
	{ }
	bool isBreedParallelSafe() const override
	{
		return false;
	}
};
#endif

// Copies the halls-of-fame at the start of the probed generation.
class W3HofProbeOp : public Beagle::Operator
{
public:
	typedef Beagle::AllocatorT<W3HofProbeOp, Beagle::Operator::Alloc> Alloc;
	W3HofProbeOp() :
		Beagle::Operator("W3HofProbeOp")
	{ }
	void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override
	{
		if((gProbe == nullptr) || (ioContext.getGeneration() != gProbe->mGeneration)) return;
		gProbe->mVivaHOFBefore = new Beagle::HallOfFame;
		if(ioContext.getVivarium().getHallOfFame() != NULL)
			gProbe->mVivaHOFBefore->copy(*ioContext.getVivarium().getHallOfFame(), ioContext.getSystem());
		gProbe->mDemeHOFBefore = new Beagle::HallOfFame;
		if(ioDeme.getHallOfFame() != NULL)
			gProbe->mDemeHOFBefore->copy(*ioDeme.getHallOfFame(), ioContext.getSystem());
	}
};

struct Run
{
	Beagle::System::Handle   mSystem;
	Beagle::Vivarium::Handle mVivarium;
};

// Runs an evolution whose main loop is the probe, inStrategy (XML of the
// replacement strategy) and statistics, with the given extra arguments.
Run runEvolution(const std::string& inStrategy, const std::vector<std::string>& inArgs, bool inMulti = false,
                 bool inHistory = false)
{
	static unsigned int         sCount = 0;
	const std::string           lStats = inMulti ? "<StatsCalcFitnessMultiObjOp/>" : "<StatsCalcFitnessSimpleOp/>";
	const std::string           lEval = inMulti ? "<W3MultiEvalOp/>" : "<W3EvalOp/>";
	const std::filesystem::path lConf = std::filesystem::temp_directory_path() /
		("beagle_w3_breeder_" + std::to_string(getpid()) + "_" + std::to_string(sCount++) + ".conf");
	{
		std::ofstream lFile(lConf);
		lFile << "<?xml version=\"1.0\"?><Beagle><Evolver><BootStrapSet><BitStr-InitUniformOp/>" << lEval << lStats
		      << "<TermMaxGenOp/></BootStrapSet><MainLoopSet><W3HofProbeOp/>" << inStrategy << lStats
		      << "<TermMaxGenOp/></MainLoopSet></Evolver></Beagle>\n";
	}
	std::vector<std::string> lArgs = {"test_w3_breeder", "-OBconf=" + lConf.string(), "-OBlg.console.level=0",
	                                  "-OBlg.file.name=", "-OBec.hof.vivasize=5", "-OBec.hof.demesize=3"};
	lArgs.insert(lArgs.end(), inArgs.begin(), inArgs.end());
	std::vector<char*> lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);

#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	const int lSavedThreads = omp_get_max_threads();
#endif
	Run lRun;
	lRun.mSystem = new Beagle::System;
	lRun.mSystem->addPackage(new Beagle::BitStr::Package(12));
	if(inMulti) {
		lRun.mSystem->addPackage(new Beagle::EMO::PackageMultiObj);
		lRun.mSystem->setEvaluationOp("W3MultiEvalOp", new W3MultiEvalOp::Alloc);
	} else {
		lRun.mSystem->setEvaluationOp("W3EvalOp", new W3EvalOp::Alloc);
	}
	if(inHistory) lRun.mSystem->addComponent(new Beagle::History);
	lRun.mSystem->getFactory().insertAllocator("W3HofProbeOp", new W3HofProbeOp::Alloc);
#if !defined(W3_BASE_RECORD)
	if(inMulti == false) lRun.mSystem->getFactory().insertAllocator("W3NoFilterEvalOp", new W3NoFilterEvalOp::Alloc);
	lRun.mSystem->getFactory().insertAllocator("W3UnsafeSelectOp", new W3UnsafeSelectOp::Alloc);
#endif
	Beagle::Evolver::Handle lEvolver = new Beagle::Evolver;
	lRun.mVivarium = new Beagle::Vivarium;
	std::ostringstream lCapture;
	std::streambuf*    lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		lEvolver->initialize(lRun.mSystem, int(lArgs.size()), lArgv.data());
		lEvolver->evolve(lRun.mVivarium, lRun.mSystem);
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		std::filesystem::remove(lConf);
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
		omp_set_num_threads(lSavedThreads);
#endif
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	std::filesystem::remove(lConf);
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	omp_set_num_threads(lSavedThreads);
#endif
	return lRun;
}

void describeIndividual(std::ostream& ioOS, const Beagle::Individual& inIndividual)
{
	const Beagle::BitStr::BitString& lBits = *dynamic_cast<const Beagle::BitStr::BitString*>(inIndividual[0].getPointer());
	for(unsigned int i = 0; i < lBits.size(); ++i) ioOS << (lBits[i] ? '1' : '0');
	ioOS << ':';
	if(inIndividual.getFitness() == NULL) {
		ioOS << "null";
	} else if(!inIndividual.getFitness()->isValid()) {
		ioOS << "invalid";
	} else if(const Beagle::EC::FitnessSimple* lSimple = dynamic_cast<const Beagle::EC::FitnessSimple*>(inIndividual.getFitness().getPointer())) {
		ioOS << lSimple->getValue();
	} else if(const Beagle::EMO::FitnessMultiObj* lMulti = dynamic_cast<const Beagle::EMO::FitnessMultiObj*>(inIndividual.getFitness().getPointer())) {
		for(double lValue : *lMulti) ioOS << lValue << ',';
	}
}

void describeHOF(std::ostream& ioOS, const Beagle::HallOfFame* inHOF)
{
	if(inHOF == nullptr) {
		ioOS << "nohof;";
		return;
	}
	for(unsigned int i = 0; i < inHOF->size(); ++i) {
		describeIndividual(ioOS, *(*inHOF)[i].mIndividual);
		ioOS << '@' << (*inHOF)[i].mGeneration << '/' << (*inHOF)[i].mDemeIndex << ';';
	}
}

void describeStats(std::ostream& ioOS, const Beagle::Stats* inStats)
{
	if(inStats == nullptr) {
		ioOS << "nostats;";
		return;
	}
	for(const char* lItem : {"processed", "total-processed"}) {
		if(inStats->existItem(lItem)) ioOS << lItem << '=' << inStats->getItem(lItem) << ';';
	}
}

// The final vivarium as text: every individual, halls-of-fame, evaluation counts.
std::string describe(const Run& inRun)
{
	std::ostringstream lOS;
	for(unsigned int d = 0; d < inRun.mVivarium->size(); ++d) {
		const Beagle::Deme& lDeme = *(*inRun.mVivarium)[d];
		for(unsigned int i = 0; i < lDeme.size(); ++i) {
			describeIndividual(lOS, *lDeme[i]);
			lOS << ' ';
		}
		lOS << "| deme hof ";
		describeHOF(lOS, lDeme.getHallOfFame().getPointer());
		lOS << " stats ";
		describeStats(lOS, lDeme.getStats().getPointer());
	}
	lOS << "| viva hof ";
	describeHOF(lOS, inRun.mVivarium->getHallOfFame().getPointer());
	lOS << " stats ";
	describeStats(lOS, inRun.mVivarium->getStats().getPointer());
	return lOS.str();
}

std::uint64_t fnv1a(const std::string& inText)
{
	std::uint64_t lHash = 14695981039346656037ULL;
	for(unsigned char lChar : inText) {
		lHash ^= lChar;
		lHash *= 1099511628211ULL;
	}
	return lHash;
}

std::string hex(std::uint64_t inValue)
{
	char lBuffer[32];
	std::snprintf(lBuffer, sizeof(lBuffer), "%016llx", (unsigned long long)inValue);
	return lBuffer;
}

std::vector<std::string> threadArgs(unsigned int inThreads)
{
#if defined(BEAGLE_USE_OMP_R)
	return {"-OBec.omp.threads=" + std::to_string(inThreads)};
#else
	(void)inThreads;
	return {};
#endif
}

std::vector<std::string> concat(std::vector<std::string> inA, const std::vector<std::string>& inB)
{
	inA.insert(inA.end(), inB.begin(), inB.end());
	return inA;
}

// Breeder trees of the cases.
const std::string gOneMaxTree =
	"<W3EvalOp><BitStr-CrossoverOnePointOp><SelectTournamentOp/><SelectTournamentOp/></BitStr-CrossoverOnePointOp></W3EvalOp>"
	"<W3EvalOp><BitStr-MutationFlipBitOp><SelectTournamentOp/></BitStr-MutationFlipBitOp></W3EvalOp>"
	"<SelectTournamentOp/>";
const std::string gRandomTree =
	"<W3EvalOp><BitStr-CrossoverOnePointOp><SelectRandomOp/><SelectRandomOp/></BitStr-CrossoverOnePointOp></W3EvalOp>"
	"<W3EvalOp><BitStr-MutationFlipBitOp><SelectRandomOp/></BitStr-MutationFlipBitOp></W3EvalOp>";
// One evaluation per offspring.
const std::string gInvalidateTree =
	"<W3EvalOp><InvalidateFitnessOp><BitStr-MutationFlipBitOp><SelectTournamentOp/></BitStr-MutationFlipBitOp></InvalidateFitnessOp></W3EvalOp>";
// An evaluation nested under a mutation, under an evaluation.
const std::string gNestedTree =
	"<W3EvalOp><BitStr-MutationFlipBitOp><W3EvalOp><InvalidateFitnessOp><BitStr-MutationFlipBitOp><SelectTournamentOp/>"
	"</BitStr-MutationFlipBitOp></InvalidateFitnessOp></W3EvalOp></BitStr-MutationFlipBitOp></W3EvalOp>";

struct Case
{
	std::string              mName;
	std::string              mStrategy;
	std::vector<std::string> mArgs;
	bool                     mMulti;
	std::uint64_t            mDigestLibcxx;     // recorded with the 4.0.0 serial loop, Apple clang (libc++)
	std::uint64_t            mDigestLibstdcxx;  // recorded with the 4.0.0 serial loop, g++ (libstdc++)
};

// The heap and sort algorithms of the two standard libraries order ties
// differently (the elitism heap of GenerationalOp, the halls-of-fame), so each
// has its own digests.
std::string expected(const Case& inCase)
{
#if defined(_LIBCPP_VERSION)
	return hex(inCase.mDigestLibcxx);
#else
	return hex(inCase.mDigestLibstdcxx);
#endif
}

std::vector<Case> characterizationCases()
{
	const std::vector<std::string> lCommon = {"-OBec.rand.seed=7", "-OBec.term.maxgen=4", "-OBbitstr.mutflip.indpb=0.5"};
	return {
		{"generational", "<GenerationalOp>" + gOneMaxTree + "</GenerationalOp>", concat(lCommon, {"-OBec.pop.size=40"}), false, 0xa71e4ae723e31a63ULL, 0x481aa3d9877112bdULL},
		{"generational-elitism", "<GenerationalOp>" + gOneMaxTree + "</GenerationalOp>",
		 concat(lCommon, {"-OBec.pop.size=40", "-OBec.elite.keepsize=3"}), false, 0xad93b68870c3cb0bULL, 0x3e1f5c98eab3248aULL},
		{"mu-comma-lambda", "<MuCommaLambdaOp>" + gRandomTree + "</MuCommaLambdaOp>", concat(lCommon, {"-OBec.pop.size=20"}), false, 0x16208cdd4afe6060ULL, 0xd59b53446a648b2fULL},
		{"mu-plus-lambda", "<MuPlusLambdaOp>" + gRandomTree + "</MuPlusLambdaOp>", concat(lCommon, {"-OBec.pop.size=20"}), false, 0xe533a8b6f60d017dULL, 0x6b4028167fa7121cULL},
		{"one-comma-lambda-adapted",
		 "<OneCommaLambdaAdaptedOp><W3EvalOp><BitStr-MutationFlipBitOp><SelectRandomOp/></BitStr-MutationFlipBitOp></W3EvalOp></OneCommaLambdaAdaptedOp>",
		 concat(lCommon, {"-OBec.pop.size=1", "-OBec.1cladp.lambdainit=9"}), false, 0x6ae03d3e2179a5baULL, 0xb36ea5fe79967c06ULL},
		{"nsga2",
		 "<NSGA2Op><W3MultiEvalOp><BitStr-CrossoverOnePointOp><SelectRandomOp/><SelectRandomOp/></BitStr-CrossoverOnePointOp></W3MultiEvalOp>"
		 "<W3MultiEvalOp><BitStr-MutationFlipBitOp><SelectRandomOp/></BitStr-MutationFlipBitOp></W3MultiEvalOp></NSGA2Op>",
		 // nsga2: recorded again in 4.1.0 W5 (E2), whose two-objective sort lists
		 // each front after the first in increasing index (4.0.0, with its order of
		 // discovery: 0x274e7542bcd6a810 with both libraries). The two libraries now
		 // differ because the new front order reaches ties of the unstable std::sort
		 // of the crowding distance, which libc++ and libstdc++ order differently.
		 concat(lCommon, {"-OBec.pop.size=24"}), true, 0x7874c4549715f23eULL, 0x2ec8e010fc5f0f7eULL},
	};
}

std::string runDigest(const Case& inCase, const std::vector<std::string>& inExtra, std::set<int>* outThreads = nullptr,
                      bool inHistory = false, std::string inStrategy = "")
{
	Probe lProbe;
	gProbe = &lProbe;
	Run lRun;
	try {
		lRun = runEvolution(inStrategy.empty() ? inCase.mStrategy : inStrategy, concat(inCase.mArgs, inExtra), inCase.mMulti, inHistory);
	} catch(...) {
		gProbe = nullptr;
		throw;
	}
	gProbe = nullptr;
	if(outThreads != nullptr) *outThreads = lProbe.mMainLoopThreads;
	return hex(fnv1a(describe(lRun)));
}

// Replaces every SelectTournamentOp of a tree with W3UnsafeSelectOp.
std::string withUnsafeSelection(std::string inStrategy)
{
	const std::string lFrom = "<SelectTournamentOp/>";
	const std::string lTo = "<W3UnsafeSelectOp/>";
	for(std::size_t lPos = inStrategy.find(lFrom); lPos != std::string::npos; lPos = inStrategy.find(lFrom, lPos + lTo.size()))
		inStrategy.replace(lPos, lFrom.size(), lTo);
	return inStrategy;
}

} // namespace

TEST_CASE("W3: the replacement strategies give the 4.0.0 offspring on the serial path")
{
#if defined(BEAGLE_USE_OMP_NR)
	// DYNAMIC mode has no ec.omp.threads (threadArgs() gives nothing): with more
	// than one runtime thread the strategies breed in parallel, in an order that
	// is not reproducible by design. One runtime thread gives the serial path.
	const int lSavedThreads = omp_get_max_threads();
	omp_set_num_threads(1);
#endif
	for(const Case& lCase : characterizationCases()) {
		CAPTURE(lCase.mName);
		CHECK(runDigest(lCase, threadArgs(1)) == expected(lCase));
	}
#if defined(BEAGLE_USE_OMP_NR)
	omp_set_num_threads(lSavedThreads);
#endif
}

#if !defined(W3_BASE_RECORD)

TEST_CASE("W3: an operator that is not parallel-safe keeps the breeder serial")
{
	const Case    lCase = characterizationCases()[0];
	std::set<int> lThreads;
	CHECK(runDigest(lCase, threadArgs(4), &lThreads, false, withUnsafeSelection(lCase.mStrategy)) == expected(lCase));
	CHECK(lThreads == std::set<int>{0});
}

TEST_CASE("W3: a History component keeps the breeder serial")
{
	const Case    lCase = characterizationCases()[0];
	std::set<int> lThreads;
	CHECK(runDigest(lCase, threadArgs(4), &lThreads, true) == expected(lCase));
	CHECK(lThreads == std::set<int>{0});
}

TEST_CASE("W3: the library breeders declare whether they can breed in parallel")
{
	CHECK(Beagle::EC::SelectTournamentOp().isBreedParallelSafe());
	CHECK(Beagle::EC::SelectRandomOp().isBreedParallelSafe());
	CHECK(Beagle::EC::InvalidateFitnessOp().isBreedParallelSafe());
	CHECK(W3EvalOp().isBreedParallelSafe());
	CHECK(Beagle::BitStr::MutationFlipBitOp().isBreedParallelSafe());
	CHECK(Beagle::BitStr::CrossoverOnePointOp().isBreedParallelSafe());
	CHECK_FALSE(Beagle::EC::AdaptBreedingProbaOp().isBreedParallelSafe());
	CHECK_FALSE(W3UnsafeSelectOp().isBreedParallelSafe());
}

#endif // !W3_BASE_RECORD

#if defined(BEAGLE_USE_OMP_R)

TEST_CASE("W3: ec.omp.breed=0 keeps the breeder serial")
{
	const Case    lCase = characterizationCases()[0];
	std::set<int> lThreads;
	CHECK(runDigest(lCase, concat(threadArgs(4), {"-OBec.omp.breed=0"}), &lThreads) == expected(lCase));
	CHECK(lThreads == std::set<int>{0});
}

TEST_CASE("W3: with 4 threads, every strategy breeds in parallel and reproducibly")
{
	for(const Case& lCase : characterizationCases()) {
		CAPTURE(lCase.mName);
		std::set<int>     lThreads;
		const std::string lFirst = runDigest(lCase, threadArgs(4), &lThreads);
		CHECK(lThreads.size() > 1);
		CHECK(runDigest(lCase, threadArgs(4)) == lFirst);
	}
}

TEST_CASE("W6: the hall-of-fame filter of a parallel breeding changes no result")
{
	// Same runs with the filter on (W3EvalOp) and off (W3NoFilterEvalOp), with
	// halls of 5 (vivarium) and 3 (deme) entries, so that the markers matter, and
	// of 1 entry, so that filtered offspring record nothing.
	for(const Case& lCase : characterizationCases()) {
		if(lCase.mMulti) continue;
		for(const std::vector<std::string>& lSizes : {std::vector<std::string>{},
		                                              std::vector<std::string>{"-OBec.hof.vivasize=1", "-OBec.hof.demesize=0"},
		                                              std::vector<std::string>{"-OBec.hof.vivasize=0", "-OBec.hof.demesize=2"}}) {
			CAPTURE(lCase.mName);
			CAPTURE(lSizes.size());
			std::string lUnfiltered = lCase.mStrategy;
			for(const std::string lTag : {"W3EvalOp>"}) {
				for(std::size_t lPos = lUnfiltered.find(lTag); lPos != std::string::npos; lPos = lUnfiltered.find(lTag, lPos + 1)) {
					lUnfiltered.replace(lPos, lTag.size(), "W3NoFilterEvalOp>");
				}
			}
			const std::vector<std::string> lArgs = concat(threadArgs(4), lSizes);
			CHECK(runDigest(lCase, lArgs) == runDigest(lCase, lArgs, nullptr, false, lUnfiltered));
			// All fitnesses tied: the order of the hall entries depends on every update.
			Probe lTied;
			lTied.mConstantFitness = true;
			gProbe = &lTied;
			const std::string lFilteredTied = hex(fnv1a(describe(runEvolution(lCase.mStrategy, concat(lCase.mArgs, lArgs)))));
			const std::string lUnfilteredTied = hex(fnv1a(describe(runEvolution(lUnfiltered, concat(lCase.mArgs, lArgs)))));
			gProbe = nullptr;
			CHECK(lFilteredTied == lUnfilteredTied);
		}
	}
}

#endif // BEAGLE_USE_OMP_R

#if !defined(BEAGLE_USE_OMP_NR)

namespace
{

// Runs inTree in a generational strategy with 4 threads (when OpenMP is
// built) and checks that the halls-of-fame after the probed generation are
// those obtained by replaying its evaluations, in offspring order, on the
// halls-of-fame of the start of that generation. Under a static schedule,
// thread t breeds a contiguous block of offspring, after the blocks of the
// threads below t: the offspring order is the order of (thread, rank).
void checkHallOfFameReplay(const std::string& inTree)
{
	Probe lProbe;
	lProbe.mGeneration = 3;
	gProbe = &lProbe;
	Run lRun = runEvolution("<GenerationalOp>" + inTree + "</GenerationalOp>",
	                        concat(threadArgs(4), {"-OBec.rand.seed=3", "-OBec.term.maxgen=3", "-OBec.pop.size=40", "-OBbitstr.mutflip.indpb=1"}));
	gProbe = nullptr;

	std::vector<Record> lRecords = lProbe.mRecords;
	std::stable_sort(lRecords.begin(), lRecords.end(), [](const Record& inA, const Record& inB) {
		return (inA.mThread < inB.mThread) || ((inA.mThread == inB.mThread) && (inA.mSeq < inB.mSeq));
	});
	REQUIRE(lRecords.size() >= 5);

	Beagle::Context lContext;
	lContext.setSystemHandle(lRun.mSystem);
	lContext.setVivariumHandle(lRun.mVivarium);
	lContext.setDemeHandle((*lRun.mVivarium)[0]);
	lContext.setDemeIndex(0);
	lContext.setGeneration(3);
	for(const Record& lRecord : lRecords) {
		lProbe.mDemeHOFBefore->updateWithIndividual(3, *lRecord.mCopy, lContext);
		lProbe.mVivaHOFBefore->updateWithIndividual(5, *lRecord.mCopy, lContext);
	}
	std::ostringstream lExpected, lActual;
	describeHOF(lExpected, lProbe.mDemeHOFBefore.getPointer());
	describeHOF(lExpected, lProbe.mVivaHOFBefore.getPointer());
	describeHOF(lActual, (*lRun.mVivarium)[0]->getHallOfFame().getPointer());
	describeHOF(lActual, lRun.mVivarium->getHallOfFame().getPointer());
	CHECK(lActual.str() == lExpected.str());

	// Evaluation counts: the statistics count every evaluation.
	unsigned int lTotal = 0;
	for(const std::pair<const unsigned int, unsigned int>& lCount : lProbe.mEvaluationsPerGeneration) lTotal += lCount.second;
	CHECK((*lRun.mVivarium)[0]->getStats()->getItem("processed") == lProbe.mEvaluationsPerGeneration[3]);
	CHECK((*lRun.mVivarium)[0]->getStats()->getItem("total-processed") == lTotal);
	CHECK(lRun.mVivarium->getStats()->getItem("total-processed") == lTotal);
#if defined(BEAGLE_USE_OMP_R)
	CHECK(lProbe.mMainLoopThreads.size() > 1);
#endif
}

} // namespace

TEST_CASE("W3: the halls-of-fame and counters after a generation follow the offspring order")
{
	checkHallOfFameReplay(gInvalidateTree);
	checkHallOfFameReplay(gOneMaxTree);
}

TEST_CASE("W3: an evaluation nested in a breeder tree updates the halls-of-fame with the individual it evaluated")
{
	checkHallOfFameReplay(gNestedTree);
}

TEST_CASE("W3: the exception of the lowest offspring is the one reported")
{
	Probe lProbe;
	lProbe.mGeneration = 2;
	lProbe.mThrowOdd = true;
	gProbe = &lProbe;
	std::string lMessage;
	try {
		runEvolution("<GenerationalOp>" + gInvalidateTree + "</GenerationalOp>",
		             concat(threadArgs(4), {"-OBec.rand.seed=3", "-OBec.term.maxgen=3", "-OBec.pop.size=40"}));
	} catch(Beagle::Exception& inException) {
		lMessage = inException.getMessage();
	}
	gProbe = nullptr;
	CHECK(lMessage.find("W3 thread 0 seq 1") != std::string::npos);
}

TEST_CASE("W3: (1,lambda) adapted keeps the first of the best offspring")
{
	// Every offspring has the same fitness: the first one bred is kept.
	Probe lProbe;
	lProbe.mGeneration = 1;
	lProbe.mConstantFitness = true;
	gProbe = &lProbe;
	Run lRun = runEvolution(
		"<OneCommaLambdaAdaptedOp><W3EvalOp><InvalidateFitnessOp><BitStr-MutationFlipBitOp><SelectRandomOp/></BitStr-MutationFlipBitOp>"
		"</InvalidateFitnessOp></W3EvalOp></OneCommaLambdaAdaptedOp>",
		concat(threadArgs(4), {"-OBec.rand.seed=5", "-OBec.term.maxgen=1", "-OBec.pop.size=1", "-OBec.1cladp.lambdainit=16", "-OBbitstr.mutflip.indpb=1", "-OBbitstr.mutflip.bitpb=0.5"}));
	gProbe = nullptr;
	const Record* lFirst = nullptr;
	for(const Record& lRecord : lProbe.mRecords)
		if((lRecord.mThread == 0) && (lRecord.mSeq == 0)) lFirst = &lRecord;
	REQUIRE(lFirst != nullptr);
	CHECK(lProbe.mRecords.size() == 16);
	std::ostringstream lExpected, lActual;
	describeIndividual(lExpected, *lFirst->mCopy);
	describeIndividual(lActual, *(*(*lRun.mVivarium)[0])[0]);
	CHECK(lActual.str() == lExpected.str());
}

#endif // !BEAGLE_USE_OMP_NR
