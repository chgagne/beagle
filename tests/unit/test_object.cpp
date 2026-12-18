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

// The Object reference count is atomic (issue #23): handles to one object
// can be copied and dropped from several threads at once.

#include "doctest.h"

#include "Beagle/Core.hpp"

#include <atomic>
#include <thread>
#include <vector>

namespace
{

std::atomic<unsigned int> gDestroyed(0);

class CountedObject : public Beagle::Object
{
public:
	~CountedObject() { ++gDestroyed; }
};

}

TEST_CASE("Concurrent handle copies keep the reference count exact")
{
	gDestroyed = 0;
	{
		Beagle::Pointer lShared = new CountedObject;
		CHECK(lShared->getRefCounter() == 1);
		constexpr unsigned int   lThreads = 8;
		constexpr unsigned int   lRounds = 100000;
		std::vector<std::thread> lWorkers;
		for(unsigned int i = 0; i < lThreads; ++i) {
			lWorkers.emplace_back([&lShared]() {
				for(unsigned int j = 0; j < lRounds; ++j) {
					Beagle::Pointer lCopy(lShared);
					Beagle::Pointer lOther = lCopy;
				}
			});
		}
		for(auto& lWorker : lWorkers) lWorker.join();
		CHECK(lShared->getRefCounter() == 1);
		CHECK(gDestroyed == 0);
	}
	CHECK(gDestroyed == 1);
}

namespace
{

std::atomic<unsigned int> gDestroyedTarget(0);
std::atomic<unsigned int> gDestroyedOwner(0);

class Target : public Beagle::Object
{
public:
	~Target() { ++gDestroyedTarget; }
};

// Holds the only handle to a Target.
class Owner : public Beagle::Object
{
public:
	Owner() :
		mTarget(new Target)
	{ }
	~Owner() { ++gDestroyedOwner; }
	Beagle::Pointer mTarget;
};

}

TEST_CASE("Assigning to a handle the only other owner of its target keeps the target alive")
{
	gDestroyedTarget = 0;
	gDestroyedOwner = 0;
	{
		// Pointer = Pointer: the source handle lives inside the object the destination holds.
		Beagle::Pointer lHandle = new Owner;
		Owner*          lOwner = static_cast<Owner*>(lHandle.getPointer());
		lHandle = lOwner->mTarget;
		CHECK(gDestroyedOwner == 1);
		CHECK(gDestroyedTarget == 0);
		REQUIRE(static_cast<bool>(lHandle.getPointer()));
		CHECK(lHandle->getRefCounter() == 1);
	}
	CHECK(gDestroyedTarget == 1);

	gDestroyedTarget = 0;
	gDestroyedOwner = 0;
	{
		// Pointer = raw pointer, same situation.
		Beagle::Pointer lHandle = new Owner;
		Owner*          lOwner = static_cast<Owner*>(lHandle.getPointer());
		lHandle = lOwner->mTarget.getPointer();
		CHECK(gDestroyedOwner == 1);
		CHECK(gDestroyedTarget == 0);
		REQUIRE(static_cast<bool>(lHandle.getPointer()));
		CHECK(lHandle->getRefCounter() == 1);
	}
	CHECK(gDestroyedTarget == 1);
}
