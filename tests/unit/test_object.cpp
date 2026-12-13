// The Object reference count is atomic (issue #23): handles to one object
// can be copied and dropped from several threads at once.

#include "doctest.h"

#include "Beagle/Core.hpp"

#include <atomic>
#include <thread>
#include <vector>

namespace {

std::atomic<unsigned int> gDestroyed(0);

class CountedObject : public Beagle::Object {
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
		constexpr unsigned int lThreads = 8;
		constexpr unsigned int lRounds = 100000;
		std::vector<std::thread> lWorkers;
		for(unsigned int i=0; i<lThreads; ++i) {
			lWorkers.emplace_back([&lShared]() {
				for(unsigned int j=0; j<lRounds; ++j) {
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
