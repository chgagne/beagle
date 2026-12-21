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

// The copy path of 4.1.0 (wave 6, group A): the allocator lookup cache of
// Factory::findAllocator(), the breeder interface without handle copies,
// copies in place and recycled individuals.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/GP.hpp"

#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

#include <unistd.h>

#if defined(BEAGLE_USE_OMP_NR)
#include <omp.h>
#endif

namespace
{

// An allocator of plain objects, told apart by address only.
Beagle::Allocator::Handle newAllocator()
{
	return new Beagle::Allocator;
}

} // namespace

TEST_CASE("W6: findAllocator gives the allocator of getAllocator, NULL for an unknown name")
{
	Beagle::Factory           lFactory;
	Beagle::Allocator::Handle lAlloc = newAllocator();
	lFactory.insertAllocator("W6Type", lAlloc);
	lFactory.aliasAllocator("W6Type", "W6Alias");
	static const std::string lName("W6Type");
	CHECK(lFactory.findAllocator(lName) == lAlloc.getPointer());
	CHECK(lFactory.findAllocator(lName) == lAlloc.getPointer());  // second call: a cache hit
	CHECK(lFactory.findAllocator("W6Alias") == lAlloc.getPointer());
	CHECK(lFactory.findAllocator("W6Unknown") == nullptr);
	CHECK(lFactory.findAllocator(lName) == lFactory.getAllocator(lName).getPointer());
}

TEST_CASE("W6: findAllocator resolves legacy names and throws for removed ones, as getAllocator")
{
	Beagle::Factory           lFactory;
	Beagle::Allocator::Handle lAlloc = newAllocator();
	lFactory.insertAllocator("W6Current", lAlloc);
	lFactory.aliasLegacyAllocator("W6Current", "W6Legacy");
	lFactory.markRemoved("W6Gone", "replaced by W6Current");
	CHECK(lFactory.findAllocator("W6Legacy") == lAlloc.getPointer());
	CHECK_THROWS_AS(lFactory.findAllocator("W6Gone"), Beagle::RunTimeException);
	CHECK_THROWS_AS(lFactory.findAllocator("W6Gone"), Beagle::RunTimeException);  // never cached
}

TEST_CASE("W6: a change to the factory's tables is seen by the next findAllocator")
{
	Beagle::Factory           lFactory;
	static const std::string  lName("W6Changing");
	Beagle::Allocator::Handle lFirst = newAllocator();
	lFactory.insertAllocator(lName, lFirst);
	REQUIRE(lFactory.findAllocator(lName) == lFirst.getPointer());

	// Removed, then another allocator under the same name (same string object).
	lFactory.removeAllocator(lName);
	CHECK(lFactory.findAllocator(lName) == nullptr);
	Beagle::Allocator::Handle lSecond = newAllocator();
	lFactory.insertAllocator(lName, lSecond);
	CHECK(lFactory.findAllocator(lName) == lSecond.getPointer());

	// A legacy alias added or a name marked removed changes the answer too.
	lFactory.removeAllocator(lName);
	lFactory.insertAllocator("W6Target", lFirst);
	lFactory.aliasLegacyAllocator("W6Target", lName);
	CHECK(lFactory.findAllocator(lName) == lFirst.getPointer());
	lFactory.markRemoved(lName, "test");
	CHECK_THROWS_AS(lFactory.findAllocator(lName), Beagle::RunTimeException);

	// Assigned from another factory: the other factory's tables answer.
	Beagle::Factory           lOther;
	Beagle::Allocator::Handle lThird = newAllocator();
	lOther.insertAllocator(lName, lThird);
	CHECK(lOther.findAllocator(lName) == lThird.getPointer());
	lFactory = lOther;
	CHECK(lFactory.findAllocator(lName) == lThird.getPointer());
}

TEST_CASE("W6: findAllocator keys on the factory and on the name, not on the address alone")
{
	Beagle::Factory           lA;
	Beagle::Factory           lB;
	Beagle::Allocator::Handle lAllocA = newAllocator();
	Beagle::Allocator::Handle lAllocB = newAllocator();
	Beagle::Allocator::Handle lAllocC = newAllocator();
	lA.insertAllocator("W6Shared", lAllocA);
	lB.insertAllocator("W6Shared", lAllocB);
	lA.insertAllocator("W6Other", lAllocC);
	std::string lName("W6Shared");
	CHECK(lA.findAllocator(lName) == lAllocA.getPointer());
	CHECK(lB.findAllocator(lName) == lAllocB.getPointer());
	CHECK(lA.findAllocator(lName) == lAllocA.getPointer());
	// The same string object now holds another name.
	lName = "W6Other";
	CHECK(lA.findAllocator(lName) == lAllocC.getPointer());
	CHECK(lB.findAllocator(lName) == nullptr);

	// A copy of a factory has its own stamp: a change to it leaves the original alone.
	Beagle::Factory lCopy(lA);
	CHECK(lCopy.findAllocator(lName) == lAllocC.getPointer());
	lCopy.removeAllocator("W6Other");
	CHECK(lCopy.findAllocator(lName) == nullptr);
	CHECK(lA.findAllocator(lName) == lAllocC.getPointer());
}

TEST_CASE("W6: a factory built at the address of a destroyed one does not reuse its cached lookups")
{
	static const std::string               lName("W6Reborn");
	Beagle::Allocator::Handle              lFirst = newAllocator();
	Beagle::Allocator::Handle              lSecond = newAllocator();
	alignas(Beagle::Factory) unsigned char lStorage[sizeof(Beagle::Factory)];
	Beagle::Factory*                       lFactory = new(lStorage) Beagle::Factory;
	lFactory->insertAllocator(lName, lFirst);
	CHECK(lFactory->findAllocator(lName) == lFirst.getPointer());
	lFactory->~Factory();
	lFactory = new(lStorage) Beagle::Factory;
	CHECK(lFactory->findAllocator(lName) == nullptr);
	lFactory->insertAllocator(lName, lSecond);
	CHECK(lFactory->findAllocator(lName) == lSecond.getPointer());
	lFactory->~Factory();
}

TEST_CASE("W6: findAllocator gives each thread the right allocator")
{
	Beagle::Factory           lFactory;
	static const std::string  lName("W6Threads");
	Beagle::Allocator::Handle lAlloc = newAllocator();
	lFactory.insertAllocator(lName, lAlloc);
	std::vector<int>         lOk(4, 0);
	std::vector<std::thread> lThreads;
	for(unsigned int t = 0; t < lOk.size(); ++t) {
		lThreads.emplace_back([&lFactory, &lAlloc, &lOk, t]() {
			bool lAllOk = true;
			for(unsigned int i = 0; i < 1000; ++i) {
				lAllOk = lAllOk && (lFactory.findAllocator(lName) == lAlloc.getPointer());
				lAllOk = lAllOk && (lFactory.findAllocator("W6Missing") == nullptr);
			}
			lOk[t] = lAllOk ? 1 : 0;
		});
	}
	for(std::thread& lThread : lThreads) lThread.join();
	for(int lValue : lOk) CHECK(lValue == 1);
}

TEST_CASE("W6: the types of the library return their name as a string that outlives the call")
{
	// findAllocator() caches by the address of the name: the getType() of the
	// types copied in the hot loops returns the same string object every call.
	Beagle::Individual        lIndividual;
	Beagle::EC::FitnessSimple lFitness;
	Beagle::BitStr::BitString lBits;
	CHECK(&lIndividual.getType() == &Beagle::Individual().getType());
	CHECK(&lFitness.getType() == &Beagle::EC::FitnessSimple().getType());
	CHECK(&lBits.getType() == &Beagle::BitStr::BitString().getType());
}

// 4.1.0 changed the signature of BreederOp::breed(): the child node is passed by
// const reference. A user override with the 4.0.0 signature (by value) would
// hide the method instead of overriding it; `override` makes that an error.
static_assert(std::is_same<decltype(&Beagle::BreederOp::breed),
                           Beagle::Individual::Handle (Beagle::BreederOp::*)(Beagle::Individual::Bag&,
                                                                             const Beagle::BreederNode::Handle&,
                                                                             Beagle::Context&)>::value,
              "BreederOp::breed takes the child node by const reference");

TEST_CASE("W6: the breeder tree accessors give the node's own operator and handles")
{
	Beagle::BreederNode::Handle lRoot = new Beagle::BreederNode(new Beagle::EC::SelectTournamentOp);
	Beagle::BreederNode::Handle lChild = new Beagle::BreederNode(new Beagle::EC::SelectRandomOp);
	Beagle::BreederNode::Handle lSibling = new Beagle::BreederNode;
	lRoot->setFirstChild(lChild);
	lRoot->setNextSibling(lSibling);
	const unsigned int lCount = lChild->getRefCounter();
	CHECK(dynamic_cast<Beagle::EC::SelectTournamentOp*>(lRoot->getBreederOp()) != nullptr);
	CHECK(lSibling->getBreederOp() == nullptr);
	CHECK(&lRoot->getFirstChild() == &lRoot->getFirstChild());
	CHECK(lRoot->getFirstChild().getPointer() == lChild.getPointer());
	CHECK(lRoot->getNextSibling().getPointer() == lSibling.getPointer());
	CHECK(lChild->getRefCounter() == lCount);  // no handle copy
	CHECK(lChild->getFirstChild().getPointer() == nullptr);
}

namespace
{

// A fitness that refuses copies in place.
class W6NoInPlaceFitness : public Beagle::EC::FitnessSimple
{
public:
	typedef Beagle::AllocatorT<W6NoInPlaceFitness, Beagle::EC::FitnessSimple::Alloc> Alloc;
	explicit W6NoInPlaceFitness(double inValue = 0.0) :
		Beagle::EC::FitnessSimple(inValue)
	{ }
	const std::string& getType() const override
	{
		static const std::string lType("W6NoInPlaceFitness");
		return lType;
	}
	bool canCopyInPlace() const override
	{
		return false;
	}
};

// A bit string that counts its constructions, and allows copies in place or not.
class W6CountedBits : public Beagle::BitStr::BitString
{
public:
	typedef Beagle::AllocatorT<W6CountedBits, Beagle::BitStr::BitString::Alloc> Alloc;
	static std::atomic<unsigned int>                                            sConstructed;
	static std::atomic<int>                                                     sLive;
	static bool                                                                 sInPlace;
	explicit W6CountedBits(unsigned int inSize = 0, bool inModel = false) :
		Beagle::BitStr::BitString(inSize, inModel)
	{
		++sConstructed;
		++sLive;
	}
	W6CountedBits(const W6CountedBits& inOriginal) :
		Beagle::BitStr::BitString(inOriginal)
	{
		++sConstructed;
		++sLive;
	}
	~W6CountedBits() override
	{
		--sLive;
	}
	W6CountedBits&     operator=(const W6CountedBits&) = default;
	const std::string& getType() const override
	{
		static const std::string lType("W6CountedBits");
		return lType;
	}
	bool canCopyInPlace() const override
	{
		return sInPlace;
	}
};
std::atomic<unsigned int> W6CountedBits::sConstructed(0);
std::atomic<int>          W6CountedBits::sLive(0);
bool                      W6CountedBits::sInPlace = true;

Beagle::System::Handle makeBitStrSystem()
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(8));
	lSystem->getFactory().insertAllocator("W6NoInPlaceFitness", new W6NoInPlaceFitness::Alloc);
	return lSystem;
}

Beagle::Individual::Handle makeIndividual(Beagle::Fitness::Handle inFitness, const std::string& inBits)
{
	Beagle::Individual::Handle        lIndividual = new Beagle::Individual;
	Beagle::BitStr::BitString::Handle lBits = new Beagle::BitStr::BitString(inBits.size());
	for(unsigned int i = 0; i < inBits.size(); ++i) (*lBits)[i] = (inBits[i] == '1');
	lIndividual->push_back(lBits);
	lIndividual->setFitness(inFitness);
	return lIndividual;
}

} // namespace

TEST_CASE("W6: Individual::copy overwrites the destination's fitness and genotypes in place when it can")
{
	Beagle::System::Handle     lSystem = makeBitStrSystem();
	Beagle::Individual::Handle lOriginal = makeIndividual(new Beagle::EC::FitnessSimple(3.0), "10110011");
	Beagle::Individual::Handle lCopy = makeIndividual(new Beagle::EC::FitnessSimple(1.0), "0101");
	const Beagle::Fitness*     lFitness = lCopy->getFitness().getPointer();
	const Beagle::Genotype*    lGenotype = (*lCopy)[0].getPointer();
	lCopy->copy(*lOriginal, *lSystem);
	CHECK(lCopy->getFitness().getPointer() == lFitness);
	CHECK((*lCopy)[0].getPointer() == lGenotype);
	CHECK(lCopy->isIdentical(*lOriginal));
	CHECK(lCopy->getFitness()->isEqual(*lOriginal->getFitness()));

	// A part held elsewhere is not overwritten: the copy gets a new one.
	Beagle::Genotype::Handle lHeld = (*lCopy)[0];
	lCopy->copy(*makeIndividual(new Beagle::EC::FitnessSimple(2.0), "111"), *lSystem);
	CHECK((*lCopy)[0].getPointer() != lHeld.getPointer());
	CHECK(lHeld->getSize() == 8);
	CHECK((*lCopy)[0]->getSize() == 3);

	// Nor is a part of another type, or one that refuses (canCopyInPlace() false).
	Beagle::Individual::Handle lRefusing = makeIndividual(new W6NoInPlaceFitness(5.0), "1");
	Beagle::Individual::Handle lTarget = makeIndividual(new W6NoInPlaceFitness(6.0), "0");
	const Beagle::Fitness*     lTargetFitness = lTarget->getFitness().getPointer();
	lTarget->copy(*lRefusing, *lSystem);
	CHECK(lTarget->getFitness().getPointer() != lTargetFitness);
	CHECK(lTarget->getFitness()->isEqual(*lRefusing->getFitness()));
	lTarget->copy(*lOriginal, *lSystem);
	CHECK(dynamic_cast<const W6NoInPlaceFitness*>(lTarget->getFitness().getPointer()) == nullptr);
	CHECK(lTarget->isIdentical(*lOriginal));
}

TEST_CASE("W6: an individual is recyclable when its parts allow copies in place")
{
	CHECK(makeIndividual(new Beagle::EC::FitnessSimple(1.0), "01")->isRecyclable());
	CHECK(makeIndividual(NULL, "01")->isRecyclable());
	CHECK_FALSE(makeIndividual(new W6NoInPlaceFitness(1.0), "01")->isRecyclable());
	// GP trees are copied in place since the primitives they point to are no
	// longer reference counted (their copy() overwrites the whole tree).
	Beagle::GP::Individual::Handle lGP = new Beagle::GP::Individual;
	lGP->push_back(new Beagle::GP::Tree);
	CHECK(lGP->isRecyclable());
}

namespace
{

// Fitness = number of ones.
class W6OnesEvalOp : public Beagle::EvaluationOp
{
public:
	typedef Beagle::AllocatorT<W6OnesEvalOp, Beagle::EvaluationOp::Alloc> Alloc;
	W6OnesEvalOp() :
		Beagle::EvaluationOp("W6OnesEvalOp")
	{ }
	Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual, Beagle::Context&) override
	{
		const Beagle::BitStr::BitString& lBits = dynamic_cast<const Beagle::BitStr::BitString&>(*inIndividual[0]);
		unsigned int                     lOnes = 0;
		for(unsigned int i = 0; i < lBits.size(); ++i)
			if(lBits[i]) ++lOnes;
		return new Beagle::EC::FitnessSimple(double(lOnes));
	}
};

// Runs inStrategy for inGenerations generations of 40 W6CountedBits
// individuals; returns the final vivarium as XML, the number of bit strings
// constructed and the number alive at the end of the run (deme, halls of
// fame, spares).
std::string runCounted(const std::string& inStrategy, bool inInPlace, unsigned int& outConstructed,
                       unsigned int inGenerations = 6, int* outLive = nullptr)
{
	static unsigned int         sCount = 0;
	const std::filesystem::path lConf = std::filesystem::temp_directory_path() /
		("beagle_w6_recycle_" + std::to_string(getpid()) + "_" + std::to_string(sCount++) + ".conf");
	{
		std::ofstream lFile(lConf);
		lFile << "<?xml version=\"1.0\"?><Beagle><Evolver><BootStrapSet><BitStr-InitUniformOp/><W6OnesEvalOp/>"
		      << "<StatsCalcFitnessSimpleOp/><TermMaxGenOp/></BootStrapSet><MainLoopSet>" << inStrategy
		      << "<StatsCalcFitnessSimpleOp/><TermMaxGenOp/></MainLoopSet></Evolver></Beagle>\n";
	}
	std::vector<std::string> lArgs = {"test_w6", "-OBconf=" + lConf.string(), "-OBlg.console.level=0", "-OBlg.file.name=",
	                                  "-OBec.rand.seed=5", "-OBec.term.maxgen=" + std::to_string(inGenerations), "-OBec.pop.size=40",
	                                  "-OBec.hof.vivasize=3", "-OBec.hof.demesize=2"};
	std::vector<char*>       lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);

	W6CountedBits::sInPlace = inInPlace;
	W6CountedBits::sConstructed = 0;
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::BitStr::Package(16));
	lSystem->setEvaluationOp("W6OnesEvalOp", new W6OnesEvalOp::Alloc);
	lSystem->getFactory().insertAllocator("W6CountedBits", new W6CountedBits::Alloc);
	lSystem->getFactory().setConcept("Genotype", "W6CountedBits");
	Beagle::Evolver::Handle  lEvolver = new Beagle::Evolver;
	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	std::ostringstream       lCapture;
	std::streambuf*          lOldBuf = std::cout.rdbuf(lCapture.rdbuf());
	try {
		lEvolver->initialize(lSystem, int(lArgs.size()), lArgv.data());
		lEvolver->evolve(lVivarium, lSystem);
	} catch(...) {
		std::cout.rdbuf(lOldBuf);
		std::filesystem::remove(lConf);
		W6CountedBits::sInPlace = true;
		throw;
	}
	std::cout.rdbuf(lOldBuf);
	std::filesystem::remove(lConf);
	outConstructed = W6CountedBits::sConstructed;
	if(outLive != nullptr) *outLive = W6CountedBits::sLive;
	W6CountedBits::sInPlace = true;
	std::string lResult;
	for(unsigned int d = 0; d < lVivarium->size(); ++d) {
		for(unsigned int i = 0; i < (*lVivarium)[d]->size(); ++i) lResult += (*(*lVivarium)[d])[i]->serialize() + "\n";
		lResult += (*lVivarium)[d]->getHallOfFame()->serialize() + "\n";
	}
	lResult += lVivarium->getHallOfFame()->serialize();
	return lResult;
}

} // namespace

TEST_CASE("W6: the replacement strategies recycle the individuals they replace, with the same results")
{
	const std::string lTree =
		"<W6OnesEvalOp><BitStr-CrossoverOnePointOp><SelectTournamentOp/><SelectTournamentOp/></BitStr-CrossoverOnePointOp></W6OnesEvalOp>"
		"<W6OnesEvalOp><BitStr-MutationFlipBitOp><SelectTournamentOp/></BitStr-MutationFlipBitOp></W6OnesEvalOp>"
		"<SelectTournamentOp/>";
#if defined(BEAGLE_USE_OMP_NR)
	// DYNAMIC mode breeds in parallel in an order that is not reproducible by
	// design, so two runs differ whatever the recycling: one runtime thread
	// (the serial loop, which recycles too) makes the comparison meaningful.
	const int lSavedThreads = omp_get_max_threads();
	omp_set_num_threads(1);
#endif
	for(const std::string lStrategy : {"GenerationalOp", "SteadyStateOp", "MuCommaLambdaOp", "MuPlusLambdaOp"}) {
		CAPTURE(lStrategy);
		const std::string lXML = "<" + lStrategy + ">" + lTree + "</" + lStrategy + ">";
		unsigned int      lRecycled = 0;
		unsigned int      lAllocated = 0;
		const std::string lWith = runCounted(lXML, true, lRecycled);
		const std::string lWithout = runCounted(lXML, false, lAllocated);
		CHECK(lWith == lWithout);
		// Without recycling, every copy constructs a bit string; with it, most
		// copies after the first generation reuse one.
		CHECK(lRecycled * 2 < lAllocated);
	}
#if defined(BEAGLE_USE_OMP_NR)
	omp_set_num_threads(lSavedThreads);
#endif
}

TEST_CASE("W6: a deme keeps no more spares than its last breeding loop asked for")
{
	// The initialization alternative breeds without copying: the replaced
	// individuals it frees must not pile up as spares, generation after generation.
	const std::string lStrategy =
		"<SteadyStateOp>"
		"<W6OnesEvalOp><BitStr-CrossoverOnePointOp><SelectTournamentOp/><SelectTournamentOp/></BitStr-CrossoverOnePointOp></W6OnesEvalOp>"
		"<W6OnesEvalOp><BitStr-InitUniformOp/></W6OnesEvalOp>"
		"<SelectTournamentOp/></SteadyStateOp>";
	for(const unsigned int lGenerations : {5U, 40U}) {
		CAPTURE(lGenerations);
		W6CountedBits::sLive = 0;
		unsigned int lConstructed = 0;
		int          lLive = 0;
		runCounted(lStrategy, true, lConstructed, lGenerations, &lLive);
		// 40 in the deme, 3 + 2 in the halls-of-fame, at most one loop's demand of
		// spares (two copies per crossover offspring): never 40 more per generation.
		CHECK(lLive <= 40 + 5 + 2 * 40);
		CHECK(W6CountedBits::sLive == 0);  // all freed with the run
	}
}

TEST_CASE("W6: copying an individual, a deme or a vivarium into itself changes nothing")
{
	Beagle::System::Handle     lSystem = makeBitStrSystem();
	Beagle::Individual::Handle lIndividual = makeIndividual(new W6NoInPlaceFitness(4.0), "1011");
	lIndividual->copy(*lIndividual, *lSystem);
	CHECK(lIndividual->getFitness()->isEqual(W6NoInPlaceFitness(4.0)));
	CHECK((*lIndividual)[0]->getSize() == 4);

	Beagle::GP::Individual::Handle lGP = new Beagle::GP::Individual;
	lGP->push_back(new Beagle::GP::Tree);
	lGP->copy(*lGP, *lSystem);
	CHECK(lGP->size() == 1);

	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	lDeme->push_back(lIndividual);
	lDeme->addMember(new Beagle::HallOfFame);
	lDeme->copy(*lDeme, *lSystem);
	CHECK(lDeme->size() == 1);
	CHECK((*lDeme)[0].getPointer() == lIndividual.getPointer());
	CHECK(lDeme->getHallOfFame().getPointer() != nullptr);

	Beagle::Vivarium::Handle lVivarium = new Beagle::Vivarium;
	lVivarium->push_back(lDeme);
	lVivarium->copy(*lVivarium, *lSystem);
	CHECK(lVivarium->size() == 1);
	CHECK((*lVivarium)[0].getPointer() == lDeme.getPointer());
}
