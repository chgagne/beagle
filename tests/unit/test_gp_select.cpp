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

// GP::PrimitiveSet::select (4.1.0 wave 2, GP5): the roulettes of stable requests are
// published outside parallel regions and read without the critical section. The
// draws must stay those of 4.0.0 (literals recorded from the 4.0.0 code).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"

#include <string>
#include <vector>

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif

namespace
{

// The value of a register entry, to change it before the components are initialized.
template <class T>
T& entry(Beagle::Register& ioRegister, const std::string& inKey)
{
	Beagle::Object::Handle lEntry = ioRegister[inKey];
	REQUIRE(lEntry.getPointer() != nullptr);
	return Beagle::castObjectT<T&>(*lEntry);
}

// A primitive set that shows which roulettes select() reads without the lock.
class InspectableSet : public Beagle::GP::PrimitiveSet
{
public:
	typedef Beagle::PointerT<InspectableSet, Beagle::GP::PrimitiveSet::Handle> Handle;
	bool                                                                       isPublished(unsigned int inNumberArguments) const
	{
		return mStableRoulettes.find(inNumberArguments) != mStableRoulettes.end();
	}
	std::size_t getPublishedCount() const { return mStableRoulettes.size(); }
	// The 4.0.0 idiom of a subclass: change a bias, then clear mRoulettes so that the
	// next selection rebuilds.
	void setBiasClearingRoulettes(unsigned int inIndex, double inBias)
	{
		mSelectionBiases[inIndex] = inBias;
		mRoulettes.clear();
	}
};

// A leaf whose weight for eAny and eTerminal is declared context-dependent, as
// GP::Argument does; counts the calls to getSelectionWeight().
class UnstableLeaf : public Beagle::GP::Primitive
{
public:
	UnstableLeaf() :
		Beagle::GP::Primitive(0, "UNSTABLE")
	{ }
	virtual double getSelectionWeight(unsigned int inNumberArguments, Beagle::GP::Context& ioContext) const
	{
		++mWeightCalls;
		return Beagle::GP::Primitive::getSelectionWeight(inNumberArguments, ioContext);
	}
	virtual bool isSelectionWeightStable(unsigned int inNumberArguments) const
	{
		return (inNumberArguments != Beagle::GP::Primitive::eTerminal) && (inNumberArguments != Beagle::GP::Primitive::eAny);
	}
	virtual void         execute(Beagle::GP::Datum&, Beagle::GP::Context&) { }
	mutable unsigned int mWeightCalls = 0;
};

// The boolean primitives AND, OR (arity 2), NOT (arity 1), A and B (leaves).
void fillBoolSet(Beagle::GP::PrimitiveSet& ioSet)
{
	ioSet.insert(new Beagle::GP::And);
	ioSet.insert(new Beagle::GP::Or);
	ioSet.insert(new Beagle::GP::Not);
	ioSet.insert(new Beagle::GP::TokenT<Beagle::Bool>("A", Beagle::Bool(true)));
	ioSet.insert(new Beagle::GP::TokenT<Beagle::Bool>("B", Beagle::Bool(false)));
}

// A GP system on one primitive set, its components initialized (logger silent),
// with ec.omp.threads set to inThreads when the build has that parameter.
Beagle::System::Handle makeSystem(Beagle::GP::PrimitiveSet::Handle inSet, unsigned int inThreads = 1)
{
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	lSuperSet->insert(inSet);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::GP::PackageBase(lSuperSet));
	lSystem->replaceComponentsByConcepts();
	lSystem->registerComponentParams();
	Beagle::Register& lRegister = lSystem->getRegister();
	entry<Beagle::UInt>(lRegister, "lg.console.level").getWrappedValue() = 0;
	entry<Beagle::String>(lRegister, "lg.file.name").getWrappedValue() = "";
#if defined(BEAGLE_USE_OMP_R)
	entry<Beagle::UInt>(lRegister, "ec.omp.threads").getWrappedValue() = inThreads;
#else
	(void)inThreads;
#endif
	lSystem->initComponents();
	return lSystem;
}

Beagle::GP::Context::Handle makeContext(Beagle::System::Handle ioSystem)
{
	Beagle::GP::Context::Handle lContext = Beagle::castHandleT<Beagle::GP::Context>(
		ioSystem->getFactory().getConceptAllocator("Context")->allocate());
	lContext->setSystemHandle(ioSystem);
	lContext->setIndividualHandle(new Beagle::GP::Individual);
	Beagle::GP::Tree::Handle lTree = new Beagle::GP::Tree;
	lTree->setPrimitiveSetIndex(0);
	lContext->setGenotypeHandle(lTree);
	lContext->setGenotypeIndex(0);
	return lContext;
}

// Every kind of request: any, branch, terminal, arities 1 and 2, and an arity
// that no primitive has (3, an empty roulette).
const std::vector<unsigned int> gRequests = {
	Beagle::GP::Primitive::eAny, Beagle::GP::Primitive::eBranch, Beagle::GP::Primitive::eTerminal, 1, 2, 3};

// The names drawn in inRounds rounds over inRequests ("-" for a NULL handle).
std::string draw(Beagle::GP::PrimitiveSet& ioSet, Beagle::GP::Context& ioContext,
                 const std::vector<unsigned int>& inRequests, unsigned int inRounds)
{
	std::string lOut;
	for(unsigned int r = 0; r < inRounds; ++r) {
		for(unsigned int lRequest : inRequests) {
			Beagle::GP::Primitive::Handle lPrimit = ioSet.select(lRequest, ioContext);
			lOut += (lPrimit == NULL) ? std::string("-") : lPrimit->getName();
			lOut += ' ';
		}
	}
	return lOut;
}

} // namespace

TEST_CASE("GP5: select draws the 4.0.0 sequence for stable weights, before and after the thread hook")
{
	InspectableSet::Handle lSet = new InspectableSet;
	fillBoolSet(*lSet);
	Beagle::System::Handle      lSystem = makeSystem(lSet);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem);
	lSystem->getRandomizer().seed(7);
	// Recorded from the 4.0.0 code (one critical section per draw).
	CHECK(draw(*lSet, *lContext, gRequests, 6) ==
	      "B NOT A NOT OR - AND AND B NOT OR - NOT NOT A NOT OR - NOT NOT B NOT AND - OR AND A NOT OR - A NOT A NOT AND - ");
	lSet->setNumberOfThreads(1);
	CHECK(draw(*lSet, *lContext, gRequests, 6) ==
	      "AND AND B NOT OR - AND AND B NOT AND - OR NOT A NOT OR - B OR A NOT AND - B OR A NOT AND - A AND B NOT OR - ");
}

TEST_CASE("GP5: a stable roulette is published at its first serial draw and by the thread hook")
{
	InspectableSet::Handle lSet = new InspectableSet;
	fillBoolSet(*lSet);
	Beagle::System::Handle      lSystem = makeSystem(lSet);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem);
	CHECK(lSet->getPublishedCount() == 0);
	lSet->select(Beagle::GP::Primitive::eBranch, *lContext);
	CHECK(lSet->isPublished(Beagle::GP::Primitive::eBranch));
	CHECK_FALSE(lSet->isPublished(Beagle::GP::Primitive::eAny));
	// An empty roulette (no primitive of arity 3) is published too and still gives NULL.
	CHECK(lSet->select(3, *lContext).getPointer() == nullptr);
	CHECK(lSet->isPublished(3));
	CHECK(lSet->select(3, *lContext).getPointer() == nullptr);
	lSet->setNumberOfThreads(1);
	CHECK(lSet->getPublishedCount() == 2);
}

TEST_CASE("GP5: context-dependent weights keep the locked path and are rebuilt at each draw")
{
	InspectableSet::Handle lSet = new InspectableSet;
	lSet->insert(new Beagle::GP::And);
	UnstableLeaf* lLeaf = new UnstableLeaf;
	lSet->insert(lLeaf);
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("A", Beagle::Bool(true)));
	Beagle::System::Handle      lSystem = makeSystem(lSet);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem);
	for(unsigned int i = 0; i < 3; ++i) lSet->select(Beagle::GP::Primitive::eAny, *lContext);
	for(unsigned int i = 0; i < 3; ++i) lSet->select(Beagle::GP::Primitive::eBranch, *lContext);
	CHECK(lLeaf->mWeightCalls == 4);  // three eAny builds and one eBranch build
	lSet->setNumberOfThreads(2);
	CHECK_FALSE(lSet->isPublished(Beagle::GP::Primitive::eAny));
	CHECK(lSet->isPublished(Beagle::GP::Primitive::eBranch));
	for(unsigned int i = 0; i < 3; ++i) lSet->select(Beagle::GP::Primitive::eAny, *lContext);
	for(unsigned int i = 0; i < 3; ++i) lSet->select(Beagle::GP::Primitive::eBranch, *lContext);
	CHECK(lLeaf->mWeightCalls == 7);
	for(unsigned int i = 0; i < 3; ++i) lSet->select(Beagle::GP::Primitive::eTerminal, *lContext);
	CHECK(lLeaf->mWeightCalls == 10);
	CHECK_FALSE(lSet->isPublished(Beagle::GP::Primitive::eTerminal));
}

TEST_CASE("GP5: insert after a draw invalidates the published roulettes")
{
	InspectableSet::Handle lSet = new InspectableSet;
	fillBoolSet(*lSet);
	Beagle::System::Handle      lSystem = makeSystem(lSet);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem);
	lSystem->getRandomizer().seed(3);
	for(unsigned int lRequest : gRequests) lSet->select(lRequest, *lContext);
	lSet->setNumberOfThreads(1);
	CHECK(lSet->getPublishedCount() == gRequests.size());
	lSet->insert(new Beagle::GP::TokenT<Beagle::Bool>("C", Beagle::Bool(true)), 1.0e9);
	CHECK(lSet->getPublishedCount() == 0);
	for(unsigned int i = 0; i < 20; ++i) {
		CHECK(lSet->select(Beagle::GP::Primitive::eTerminal, *lContext)->getName() == "C");
	}
	CHECK(lSet->isPublished(Beagle::GP::Primitive::eTerminal));
	CHECK(lSet->select(Beagle::GP::Primitive::eBranch, *lContext)->getNumberArguments() > 0);
}

TEST_CASE("GP5: a subclass that clears mRoulettes after changing a bias gets the new weights, as in 4.0.0")
{
	InspectableSet::Handle lSet = new InspectableSet;
	fillBoolSet(*lSet);
	Beagle::System::Handle      lSystem = makeSystem(lSet);
	Beagle::GP::Context::Handle lContext = makeContext(lSystem);
	lSystem->getRandomizer().seed(5);
	for(unsigned int lRequest : gRequests) lSet->select(lRequest, *lContext);
	lSet->setNumberOfThreads(1);
	CHECK(lSet->isPublished(Beagle::GP::Primitive::eTerminal));
	// Index 3 is the token "A" (fillBoolSet).
	lSet->setBiasClearingRoulettes(3, 1.0e9);
	for(unsigned int i = 0; i < 20; ++i) {
		CHECK(lSet->select(Beagle::GP::Primitive::eTerminal, *lContext)->getName() == "A");
	}
}

#if defined(BEAGLE_HAVE_OPENMP) && defined(BEAGLE_USE_OMP_R)

TEST_CASE("GP5: two threads drawing at once from a published set give the draws of two serial runs")
{
	InspectableSet::Handle lSet = new InspectableSet;
	fillBoolSet(*lSet);
	Beagle::System::Handle                   lSystem = makeSystem(lSet, 2);
	std::vector<Beagle::GP::Context::Handle> lContexts = {makeContext(lSystem), makeContext(lSystem)};
	for(unsigned int lRequest : gRequests) lSet->select(lRequest, *lContexts[0]);
	lSet->setNumberOfThreads(2);
	REQUIRE(lSet->getPublishedCount() == gRequests.size());

	// inConcurrent false: thread 0 draws, then thread 1; true: both at once.
	auto lRun = [&](bool inConcurrent) {
		std::vector<std::string> lOut(2);
		int                      lTeam = 0;
#pragma omp parallel num_threads(2)
		{
			const int t = omp_get_thread_num();
#pragma omp single
			lTeam = omp_get_num_threads();
			lSystem->getRandomizer().seed(100 + t);
			if(inConcurrent) {
				lOut[t] = draw(*lSet, *lContexts[t], gRequests, 2000);
			} else {
				for(int lTurn = 0; lTurn < omp_get_num_threads(); ++lTurn) {
#pragma omp barrier
					if(lTurn == t) lOut[t] = draw(*lSet, *lContexts[t], gRequests, 2000);
				}
			}
		}
		REQUIRE(lTeam == 2);
		return lOut;
	};
	const std::vector<std::string> lSerial = lRun(false);
	const std::vector<std::string> lConcurrent = lRun(true);
	CHECK(lSerial[0] != lSerial[1]);
	CHECK(lConcurrent[0] == lSerial[0]);
	CHECK(lConcurrent[1] == lSerial[1]);
}

#endif // BEAGLE_HAVE_OPENMP && BEAGLE_USE_OMP_R
