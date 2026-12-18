// OpenMP builds only (issue #23). Each System owns its OpenMP component, and
// the parallel operators look it up at every call: a second System created
// after the first one is destroyed must use its own component, not a handle
// to the freed one cached by the first.

#include "doctest.h"

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <omp.h>

#include <set>
#include <sstream>
#include <string>
#include <vector>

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

class CountingEvalOp : public Beagle::EvaluationOp
{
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
			gObservations->mThreads.insert(omp_get_thread_num());
			gObservations->mTeamSize = omp_get_num_threads();
			++gObservations->mEvaluations;
		}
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
