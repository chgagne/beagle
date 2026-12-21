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

// Per-thread value slots (issue #23): GP primitives keep one value per
// OpenMP thread, so that individuals evaluated in parallel do not overwrite
// each other's terminal values. Also: exceptions from GP::PrimitiveSet::select,
// which runs in an OpenMP critical section.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"

#include <cstdint>
#include <string>
#include <vector>

TEST_CASE("PerThreadT has one slot and local() is slot 0 outside parallel regions")
{
	Beagle::PerThreadT<int> lValues(7);
	CHECK(lValues.size() == 1);
	CHECK(lValues.local() == 7);
	lValues.local() = 3;
	CHECK(lValues[0] == 3);
	const Beagle::PerThreadT<int>& lConst = lValues;
	CHECK(lConst.local() == 3);

	Beagle::PerThreadT<std::string> lDefault;
	CHECK(lDefault.size() == 1);
	CHECK(lDefault.local().empty());
}

TEST_CASE("resize keeps slot 0 and fills new slots")
{
	Beagle::PerThreadT<int> lValues(5);
	lValues.resize(4);
	REQUIRE(lValues.size() == 4);
	for(unsigned int i = 0; i < 4; ++i) CHECK(lValues[i] == 5);
	lValues[0] = 9;
	lValues[2] = 1;
	lValues.resize(6);
	REQUIRE(lValues.size() == 6);
	CHECK(lValues[0] == 9);
	CHECK(lValues[2] == 1);
	CHECK(lValues[4] == 9);
	CHECK(lValues[5] == 9);
	lValues.resize(2);
	REQUIRE(lValues.size() == 2);
	CHECK(lValues[0] == 9);
	CHECK(lValues.local() == 9);
}

TEST_CASE("Slots of different threads do not share a cache line")
{
	Beagle::PerThreadT<int> lValues(1);
	lValues.resize(4);
	for(unsigned int i = 1; i < 4; ++i) {
		const std::uintptr_t lPrevious = reinterpret_cast<std::uintptr_t>(&lValues[i - 1]);
		const std::uintptr_t lCurrent = reinterpret_cast<std::uintptr_t>(&lValues[i]);
		CHECK(lCurrent - lPrevious >= 64);
		CHECK(lCurrent % 64 == 0);
	}
}

TEST_CASE("TokenT built without a value starts value-initialized in every slot")
{
	// 4.0.0 left the value indeterminate, and setNumberOfThreads() copied it
	// (undefined behaviour for a bool, reported by UBSan in the parity example).
	Beagle::GP::TokenT<Beagle::Bool> lBool("B");
	lBool.setNumberOfThreads(3);
	CHECK(lBool.getToken().getWrappedValue() == false);
	Beagle::GP::TokenT<Beagle::Double> lDouble("D");
	lDouble.setNumberOfThreads(2);
	CHECK(lDouble.getToken().getWrappedValue() == 0.0);
}

TEST_CASE("TokenT construction value fills every slot on resize")
{
	Beagle::GP::TokenT<Beagle::Double> lToken("X", Beagle::Double(2.5));
	lToken.setNumberOfThreads(3);
	CHECK(lToken.getToken().getWrappedValue() == 2.5);
	lToken.setToken(Beagle::Double(1.0));
	CHECK(lToken.getToken().getWrappedValue() == 1.0);
}

TEST_CASE("Context thread index: unbound by default, kept by copies, resolved by PerThreadT::local(index)")
{
	Beagle::GP::Context lContext;
	CHECK(lContext.getThreadIndex() == Beagle::ThreadIndex::None);
	lContext.setThreadIndex(2);
	Beagle::GP::Context lCopy(lContext);
	CHECK(lCopy.getThreadIndex() == 2);
	Beagle::GP::Context lAssigned;
	lAssigned = lContext;
	CHECK(lAssigned.getThreadIndex() == 2);
	lContext.setThreadIndex(Beagle::ThreadIndex::None);
	CHECK(lContext.getThreadIndex() == Beagle::ThreadIndex::None);

	CHECK(Beagle::ThreadIndex::resolve(3) == 3);
	CHECK(Beagle::ThreadIndex::resolve(Beagle::ThreadIndex::None) == Beagle::ThreadIndex::current());
	CHECK(Beagle::ThreadIndex::current() == 0);
	CHECK_FALSE(Beagle::ThreadIndex::inParallel());

	Beagle::PerThreadT<int> lValues(0);
	lValues.resize(4);
	for(unsigned int i = 0; i < 4; ++i) lValues[i] = int(10 + i);
	CHECK(lValues.local(Beagle::ThreadIndex::None) == lValues.local());
#ifdef BEAGLE_HAVE_OPENMP
	CHECK(lValues.local(2) == 12);
	lValues.local(3) = 7;
	CHECK(lValues[3] == 7);
#else  // BEAGLE_HAVE_OPENMP
	// Without OpenMP there is one thread: every index is slot 0.
	CHECK(lValues.local(2) == 10);
#endif // BEAGLE_HAVE_OPENMP
}

TEST_CASE("TokenT: execute() reads the context's slot; setInputValue() writes it when the context is bound")
{
	Beagle::GP::TokenT<Beagle::Double> lToken("X", Beagle::Double(0.0));
	lToken.setNumberOfThreads(3);
	Beagle::GP::Context lUnbound;
	// An unbound context outside a parallel region sets every slot, as setValue() does.
	lToken.setInputValue(Beagle::Double(4.0), lUnbound);
	for(unsigned int i = 0; i < 3; ++i) {
		Beagle::GP::Context lBound;
		lBound.setThreadIndex(i);
		Beagle::Double lRead;
		lToken.execute(lRead, lBound);
		CHECK(lRead.getWrappedValue() == 4.0);
	}
	// A bound context writes its own slot only, even outside a parallel region
	// (since 4.1.0; 4.0.0 wrote every slot there).
	Beagle::GP::Context lBound;
	lBound.setThreadIndex(1);
	lToken.setInputValue(Beagle::Double(5.0), lBound);
	Beagle::Double lRead;
	lToken.execute(lRead, lBound);
	CHECK(lRead.getWrappedValue() == 5.0);
	lToken.execute(lRead, lUnbound);
#ifdef BEAGLE_HAVE_OPENMP
	CHECK(lRead.getWrappedValue() == 4.0);
	lBound.setThreadIndex(2);
	lToken.execute(lRead, lBound);
	CHECK(lRead.getWrappedValue() == 4.0);
#else  // BEAGLE_HAVE_OPENMP
	CHECK(lRead.getWrappedValue() == 5.0);
#endif // BEAGLE_HAVE_OPENMP
	// setToken() outside a parallel region still writes every slot.
	lToken.setToken(Beagle::Double(6.0));
	for(unsigned int i = 0; i < 3; ++i) {
		lBound.setThreadIndex(i);
		lToken.execute(lRead, lBound);
		CHECK(lRead.getWrappedValue() == 6.0);
	}
}

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>

TEST_CASE("TokenT keeps one value per thread")
{
	constexpr int                      lThreads = 4;
	Beagle::GP::TokenT<Beagle::Double> lToken("X", Beagle::Double(-1.0));
	lToken.setNumberOfThreads(lThreads);
	int lFailures = 0;
	int lTeam = 0;
#pragma omp parallel num_threads(lThreads) reduction(+ : lFailures)
	{
		const int lThread = omp_get_thread_num();
		if(lThread == 0) lTeam = omp_get_num_threads();
		for(int lRound = 0; lRound < 1000; ++lRound) {
			lToken.setValue(Beagle::Double(lThread * 1000 + lRound));
#pragma omp barrier
			Beagle::Double lRead;
			lToken.getValue(lRead);
			if(lRead.getWrappedValue() != double(lThread * 1000 + lRound)) ++lFailures;
			if(lToken.getToken().getWrappedValue() != double(lThread * 1000 + lRound)) ++lFailures;
#pragma omp barrier
		}
	}
	CHECK(lTeam == lThreads);
	CHECK(lFailures == 0);
}

TEST_CASE("A serial setValue or setToken reaches every thread")
{
	constexpr int                      lThreads = 4;
	Beagle::GP::TokenT<Beagle::Double> lToken("X", Beagle::Double(1.0));
	lToken.setNumberOfThreads(lThreads);
	// Resizing to the same count again (as GP::EvaluationOp does each generation) keeps the slots.
	lToken.setValue(Beagle::Double(7.0));
	lToken.setNumberOfThreads(lThreads);
	int lFailures = 0;
	int lTeam = 0;
#pragma omp parallel num_threads(lThreads) reduction(+ : lFailures)
	{
		if(omp_get_thread_num() == 0) lTeam = omp_get_num_threads();
		if(lToken.getToken().getWrappedValue() != 7.0) ++lFailures;
	}
	CHECK(lTeam == lThreads);
	CHECK(lFailures == 0);

	lToken.setToken(Beagle::Double(8.5));
	lTeam = 0;
#pragma omp parallel num_threads(lThreads) reduction(+ : lFailures)
	{
		if(omp_get_thread_num() == 0) lTeam = omp_get_num_threads();
		if(lToken.getToken().getWrappedValue() != 8.5) ++lFailures;
	}
	CHECK(lTeam == lThreads);
	CHECK(lFailures == 0);
}

TEST_CASE("TokenT in a team of one nested in a parallel region: the bound context keeps its outer thread's slot")
{
	constexpr int                      lThreads = 2;
	Beagle::GP::TokenT<Beagle::Double> lToken("X", Beagle::Double(0.0));
	lToken.setNumberOfThreads(lThreads);
	std::vector<Beagle::GP::Context> lContexts(lThreads);
	for(int t = 0; t < lThreads; ++t) lContexts[t].setThreadIndex(t);
	int lFailures = 0;
#pragma omp parallel num_threads(lThreads) reduction(+ : lFailures)
	{
		const int            lOuter = omp_get_thread_num();
		Beagle::GP::Context& lContext = lContexts[lOuter];
#pragma omp parallel num_threads(1) reduction(+ : lFailures)
		{
			// Nested parallelism is off: a team of one, whose thread number is 0.
			try {
				lToken.setInputValue(Beagle::Double(10.0 + lOuter), lContext);
				Beagle::Double lRead;
				lToken.execute(lRead, lContext);
				if(lRead.getWrappedValue() != 10.0 + lOuter) ++lFailures;
			} catch(Beagle::Exception&) {
				++lFailures;
			}
		}
	}
	CHECK(lFailures == 0);
	for(int t = 0; t < lThreads; ++t) {
		Beagle::Double lRead;
		lToken.execute(lRead, lContexts[t]);
		CHECK(lRead.getWrappedValue() == 10.0 + t);
	}
}

TEST_CASE("TokenT under OpenMP: each thread's bound context reaches its own slot; ThreadIndex follows the team")
{
	constexpr int                      lThreads = 4;
	Beagle::GP::TokenT<Beagle::Double> lToken("X", Beagle::Double(-1.0));
	lToken.setNumberOfThreads(lThreads);
	std::vector<Beagle::GP::Context> lContexts(lThreads);
	for(int t = 0; t < lThreads; ++t) lContexts[t].setThreadIndex(t);
	int lFailures = 0;
	int lTeam = 0;
#pragma omp parallel num_threads(lThreads) reduction(+ : lFailures)
	{
		const int lThread = omp_get_thread_num();
		if(lThread == 0) lTeam = omp_get_num_threads();
		if(Beagle::ThreadIndex::current() != (unsigned int)lThread) ++lFailures;
		if(omp_get_num_threads() > 1 && !Beagle::ThreadIndex::inParallel()) ++lFailures;
		Beagle::GP::Context& lContext = lContexts[lThread];
		for(int lRound = 0; lRound < 1000; ++lRound) {
			lToken.setInputValue(Beagle::Double(lThread * 1000 + lRound), lContext);
#pragma omp barrier
			Beagle::Double lRead;
			lToken.execute(lRead, lContext);
			if(lRead.getWrappedValue() != double(lThread * 1000 + lRound)) ++lFailures;
			lToken.getValue(lRead);
			if(lRead.getWrappedValue() != double(lThread * 1000 + lRound)) ++lFailures;
#pragma omp barrier
		}
	}
	CHECK(lFailures == 0);
	for(int t = 0; t < lTeam; ++t) {
		Beagle::Double lRead;
		lToken.execute(lRead, lContexts[t]);
		CHECK(lRead.getWrappedValue() == double(t * 1000 + 999));
	}
}
#endif // BEAGLE_HAVE_OPENMP

namespace
{

// A terminal whose selection weight cannot be computed.
class ThrowingWeight : public Beagle::GP::Primitive
{
public:
	ThrowingWeight() :
		Beagle::GP::Primitive(0, "THROWS")
	{ }
	virtual void   execute(Beagle::GP::Datum&, Beagle::GP::Context&) { }
	virtual double getSelectionWeight(unsigned int, Beagle::GP::Context&) const
	{
		throw Beagle_RunTimeExceptionM("selection weight unavailable");
	}
	virtual bool isSelectionWeightStable(unsigned int) const
	{
		return false;
	}
};

}

// PrimitiveSet::select updates its roulettes in an OpenMP critical section. An
// exception thrown there must still reach the caller (not std::terminate), and the
// critical section must be released (the second call would hang otherwise).
TEST_CASE("An exception from PrimitiveSet::select called serially propagates")
{
	Beagle::System::Handle      lSystem = new Beagle::System;
	Beagle::GP::Context::Handle lContext = new Beagle::GP::Context;
	lContext->setSystemHandle(lSystem);
	Beagle::GP::PrimitiveSet lSet;
	lSet.insert(new ThrowingWeight);
	CHECK_THROWS_AS(lSet.select(0, *lContext), Beagle::RunTimeException);
	CHECK_THROWS_AS(lSet.select(0, *lContext), Beagle::RunTimeException);
}

#ifdef BEAGLE_HAVE_RTTI
// GP::Tree::getRootType reads the super set in an OpenMP critical section. A missing
// GP-PrimitiveSuperSet component is an error that must reach the caller (not
// std::terminate) and release the critical section.
TEST_CASE("An exception from Tree::getRootType called serially propagates")
{
	Beagle::System::Handle      lSystem = new Beagle::System;
	Beagle::GP::Context::Handle lContext = new Beagle::GP::Context;
	lContext->setSystemHandle(lSystem);
	Beagle::GP::Tree lTree;
	CHECK_THROWS_AS(lTree.getRootType(*lContext), Beagle::RunTimeException);
	CHECK_THROWS_AS(lTree.getRootType(*lContext), Beagle::RunTimeException);
}

#ifdef BEAGLE_HAVE_OPENMP
TEST_CASE("An exception from Tree::getRootType inside a parallel region reaches the caller")
{
	Beagle::System::Handle      lSystem = new Beagle::System;
	Beagle::GP::Context::Handle lContext = new Beagle::GP::Context;
	lContext->setSystemHandle(lSystem);
	Beagle::GP::Tree lTree;
	int              lCaught = 0;
#pragma omp parallel num_threads(4) reduction(+ : lCaught)
	{
		try {
			lTree.getRootType(*lContext);
		} catch(const Beagle::RunTimeException&) {
			++lCaught;
		}
	}
	CHECK(lCaught == 4);
}
#endif // BEAGLE_HAVE_OPENMP
#endif // BEAGLE_HAVE_RTTI
