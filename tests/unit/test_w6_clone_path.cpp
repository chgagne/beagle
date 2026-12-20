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
// Factory::findAllocator(), the breeder interface without handle copies.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <string>
#include <thread>
#include <type_traits>
#include <vector>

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
