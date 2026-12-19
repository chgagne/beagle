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

// Per-thread seeding of the OpenMP randomizers (Phase 8b). Thread 0 uses the
// registered seed, thread i > 0 a seed derived from it (SplitMix64), so that
// one ec.rand.seed value fixes every thread's stream. The golden values were
// computed from the SplitMix64 definition (2026-12-14).

#include "doctest.h"

#include "Beagle/Core.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

TEST_CASE("deriveThreadSeed: thread 0 keeps the master seed")
{
	CHECK(Beagle::deriveThreadSeed(1UL, 0) == 1UL);
	CHECK(Beagle::deriveThreadSeed(5UL, 0) == 5UL);
	CHECK(Beagle::deriveThreadSeed(18446744073709551615UL, 0) == 18446744073709551615UL);
}

TEST_CASE("deriveThreadSeed: recorded seeds for threads 1 to 3")
{
	const unsigned long lMasters[4] = {1UL, 5UL, 4294967295UL, 18446744073709551615UL};
	const unsigned long lExpected[4][3] = {
		{2298633409UL, 1703865447UL, 4214379870UL},
		{2743714650UL, 2476160760UL, 275497287UL},
		{2951840192UL, 323015604UL, 1193762419UL},
		{459615264UL, 3690365641UL, 2993848809UL}};
	for(unsigned int m = 0; m < 4; ++m) {
		for(unsigned int t = 1; t < 4; ++t) {
			CAPTURE(m);
			CAPTURE(t);
			CHECK(Beagle::deriveThreadSeed(lMasters[m], t) == lExpected[m][t - 1]);
		}
	}
}

TEST_CASE("deriveThreadSeed: a zero low word is skipped")
{
	// For this master, SplitMix64 of thread 1 is 0x1234567800000000: its low
	// 32 bits are 0, so the index 1 + (1 << 32) is used instead. The retry
	// must not give the seed of thread 2.
	const unsigned long lMaster = 6650906688163428475UL;
	CHECK(Beagle::deriveThreadSeed(lMaster, 1) == 2204948730UL);
	CHECK(Beagle::deriveThreadSeed(lMaster, 2) == 2076357242UL);
	CHECK(Beagle::deriveThreadSeed(lMaster, 1) != Beagle::deriveThreadSeed(lMaster, 2));
}

TEST_CASE("deriveThreadSeed: derived seeds fit in 32 bits and are not zero")
{
	for(unsigned long lMaster = 0; lMaster < 64; ++lMaster) {
		for(unsigned int t = 1; t < 64; ++t) {
			const unsigned long lSeed = Beagle::deriveThreadSeed(lMaster, t);
			CHECK(lSeed != 0);
			CHECK(lSeed <= 0xffffffffUL);
		}
	}
}

TEST_CASE("Randomizer::drawSeed never returns 0")
{
	for(unsigned int i = 0; i < 1000; ++i) CHECK(Beagle::Randomizer::drawSeed() != 0);
}

TEST_CASE("Randomizer::initWithSeed keeps a state restored from a milestone")
{
	Beagle::System     lSystem;
	Beagle::Randomizer lOriginal;
	lOriginal.initWithSeed(7UL, lSystem);
	for(unsigned int i = 0; i < 10; ++i) lOriginal.rollInteger(0, 1000);  // move off the seeded state
	const std::string lAdvanced = lOriginal.getState();
	CHECK(lAdvanced != Beagle::Randomizer(7UL).getState());

	std::ostringstream lOut;
	{
		Beagle::XML::Streamer lStreamer(lOut);
		lOriginal.write(lStreamer, false);
	}
	std::istringstream    lIn(lOut.str());
	Beagle::XML::Document lDocument(lIn);

	Beagle::Randomizer lRestored;
	lRestored.readWithSystem(lDocument.getFirstRoot(), lSystem);
	REQUIRE(lRestored.getState() == lAdvanced);
	// The same seed as the milestone's: the restored state is kept.
	lRestored.initWithSeed(7UL, lSystem);
	const bool lKept = (lRestored.getState() == lAdvanced);
	CHECK(lKept);
	// Another seed: reseeded.
	lRestored.initWithSeed(8UL, lSystem);
	const bool lReseeded = (lRestored.getState() == Beagle::Randomizer(8UL).getState());
	CHECK(lReseeded);
}

namespace
{

// A user component holding a Randomizer, named so that it registers its
// parameters before RandomizerMulti (System::registerComponentParams walks the
// components in name order).
struct ACompWithRandomizer : public Beagle::Component
{
	Beagle::Randomizer::Handle mRandomizer;
	ACompWithRandomizer() :
		Beagle::Component("AComp"),
		mRandomizer(new Beagle::Randomizer)
	{ }
	void registerParams(Beagle::System& ioSystem) override
	{
		Beagle::Component::registerParams(ioSystem);
		mRandomizer->registerParams(ioSystem);
	}
};

}

TEST_CASE("A Randomizer that registers ec.rand.seed before RandomizerMulti leaves it usable")
{
	std::vector<std::string> lArgs = {"test_seeding", "-OBlg.console.level=0", "-OBlg.file.name=",
	                                  "-OBec.rand.seed=5"};
	std::vector<char*>       lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addComponent(new ACompWithRandomizer);
	lSystem->addPackage(new Beagle::Package);
	REQUIRE_NOTHROW(lSystem->initialize(int(lArgv.size()), &lArgv[0]));
	Beagle::Object::Handle lEntry = lSystem->getRegister().getEntry("ec.rand.seed");
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	Beagle::ULongArray* lSeeds = dynamic_cast<Beagle::ULongArray*>(lEntry.getPointer());
	REQUIRE(lSeeds != NULL);
	REQUIRE(lSeeds->size() == 1);
	CHECK((*lSeeds)[0] == 5UL);
#else
	Beagle::ULong* lSeed = dynamic_cast<Beagle::ULong*>(lEntry.getPointer());
	REQUIRE(lSeed != NULL);
	CHECK(lSeed->getWrappedValue() == 5UL);
#endif
}

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>

namespace
{

// Restores the OpenMP thread count in its destructor, so that a test that
// sets it (makeSystem) cannot leave it changed, even when it throws.
struct ThreadsGuard
{
	int mSaved;
	ThreadsGuard() :
		mSaved(omp_get_max_threads())
	{ }
	~ThreadsGuard() { omp_set_num_threads(mSaved); }
	ThreadsGuard(const ThreadsGuard&) = delete;
	ThreadsGuard& operator=(const ThreadsGuard&) = delete;
};

// A System with inThreads threads, initialized from the command-line arguments
// inArgs; returns it, or throws as System::initialize does.
Beagle::System::Handle makeSystem(unsigned int inThreads, const std::vector<std::string>& inArgs)
{
	omp_set_num_threads(int(inThreads));
	std::vector<std::string> lArgs = {"test_seeding", "-OBlg.console.level=0", "-OBlg.file.name="};
#if defined(BEAGLE_USE_OMP_R)
	lArgs.push_back("-OBec.omp.threads=" + std::to_string(inThreads));
#endif
	lArgs.insert(lArgs.end(), inArgs.begin(), inArgs.end());
	std::vector<char*> lArgv;
	for(std::string& lArg : lArgs) lArgv.push_back(&lArg[0]);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::Package);
	lSystem->initialize(int(lArgv.size()), &lArgv[0]);
	return lSystem;
}

Beagle::RandomizerMulti::Handle getMulti(Beagle::System& ioSystem)
{
	return Beagle::castHandleT<Beagle::RandomizerMulti>(ioSystem.getComponent("RandomizerMulti"));
}

Beagle::ULongArray getRegisteredSeed(Beagle::System& ioSystem)
{
	return *Beagle::castHandleT<Beagle::ULongArray>(ioSystem.getRegister().getEntry("ec.rand.seed"));
}

// Thread i's randomizer is in the state a randomizer seeded with inSeeds[i] starts in.
void checkSeeds(Beagle::System& ioSystem, const std::vector<unsigned long>& inSeeds)
{
	Beagle::RandomizerMulti::Handle lMulti = getMulti(ioSystem);
	for(unsigned int i = 0; i < inSeeds.size(); ++i) {
		CAPTURE(i);
		Beagle::Randomizer lExpected(inSeeds[i]);
		// Compared as a flag: the state texts run to 624 words.
		const bool lSameState = ((*lMulti)[i]->getState() == lExpected.getState());
		CHECK(lSameState);
	}
}

}

TEST_CASE("RandomizerMulti: one seed derives the seed of every thread")
{
	ThreadsGuard           lGuard;
	Beagle::System::Handle lSystem = makeSystem(4, {"-OBec.rand.seed=5"});
	checkSeeds(*lSystem, {5UL, 2743714650UL, 2476160760UL, 275497287UL});
	// The register keeps the value as given.
	const Beagle::ULongArray lRegistered = getRegisteredSeed(*lSystem);
	REQUIRE(lRegistered.size() == 1);
	CHECK(lRegistered[0] == 5UL);
}

TEST_CASE("RandomizerMulti: with one thread, the seed is used as is")
{
	ThreadsGuard           lGuard;
	Beagle::System::Handle lSystem = makeSystem(1, {"-OBec.rand.seed=5"});
	checkSeeds(*lSystem, {5UL});
}

TEST_CASE("RandomizerMulti: one seed per thread is used as given")
{
	ThreadsGuard           lGuard;
	Beagle::System::Handle lSystem = makeSystem(4, {"-OBec.rand.seed=11/12/13/14"});
	checkSeeds(*lSystem, {11UL, 12UL, 13UL, 14UL});
	CHECK(getRegisteredSeed(*lSystem).size() == 4);
}

TEST_CASE("RandomizerMulti: a seed list of another length is an error naming both counts")
{
	ThreadsGuard lGuard;
	std::string  lMessage;
	try {
		makeSystem(4, {"-OBec.rand.seed=11/12"});
	} catch(const Beagle::Exception& inException) {
		lMessage = inException.what();
	}
	CAPTURE(lMessage);
	CHECK(lMessage.find("2 values") != std::string::npos);
	CHECK(lMessage.find("4 threads") != std::string::npos);
}

TEST_CASE("RandomizerMulti: seed 0 draws one master seed, kept in the register")
{
	ThreadsGuard             lGuard;
	Beagle::System::Handle   lSystem = makeSystem(4, {"-OBec.rand.seed=0"});
	const Beagle::ULongArray lRegistered = getRegisteredSeed(*lSystem);
	REQUIRE(lRegistered.size() == 1);
	const unsigned long lMaster = lRegistered[0];
	CHECK(lMaster != 0);
	std::vector<unsigned long> lSeeds;
	for(unsigned int i = 0; i < 4; ++i) lSeeds.push_back(Beagle::deriveThreadSeed(lMaster, i));
	checkSeeds(*lSystem, lSeeds);
}

TEST_CASE("A plain Randomizer registered in an OpenMP build cannot be initialised from ec.rand.seed")
{
	ThreadsGuard           lGuard;
	Beagle::System::Handle lSystem = makeSystem(2, {"-OBec.rand.seed=5"});
	Beagle::Randomizer     lStray;
	lStray.registerParams(*lSystem);   // the entry is RandomizerMulti's ULongArray
	CHECK_THROWS_AS(lStray.init(*lSystem), Beagle::RunTimeException);
}

TEST_CASE("RandomizerMulti: a 0 in a seed list is drawn and written back, the others kept")
{
	ThreadsGuard             lGuard;
	Beagle::System::Handle   lSystem = makeSystem(4, {"-OBec.rand.seed=11/0/13/14"});
	const Beagle::ULongArray lRegistered = getRegisteredSeed(*lSystem);
	REQUIRE(lRegistered.size() == 4);
	CHECK(lRegistered[0] == 11UL);
	CHECK(lRegistered[1] != 0);
	CHECK(lRegistered[2] == 13UL);
	CHECK(lRegistered[3] == 14UL);
	checkSeeds(*lSystem, {11UL, lRegistered[1], 13UL, 14UL});
}

TEST_CASE("ThreadsGuard restores the thread count, also when the test throws")
{
	const int lBefore = omp_get_max_threads();
	try {
		ThreadsGuard lGuard;
		omp_set_num_threads(lBefore + 1);
		throw std::runtime_error("test");
	} catch(const std::runtime_error&) { }
	CHECK(omp_get_max_threads() == lBefore);
}

TEST_CASE("RandomizerMulti: a milestone keeps the normal value each thread's randomizer holds")
{
	// Since 4.1.0, a randomizer keeps the second value of a Box-Muller pair. Each
	// thread's randomizer keeps its own, and the milestone restores each one.
	ThreadsGuard                    lGuard;
	Beagle::System::Handle          lSystem = makeSystem(4, {"-OBec.rand.seed=5"});
	Beagle::RandomizerMulti::Handle lMulti = getMulti(*lSystem);
	const unsigned int              lNormalDraws[4] = {0, 1, 2, 3};
	for(unsigned int i = 0; i < 4; ++i)
		for(unsigned int j = 0; j < lNormalDraws[i]; ++j) (*lMulti)[i]->rollGaussian();
	std::ostringstream lOut;
	{
		Beagle::XML::Streamer lStreamer(lOut);
		lMulti->write(lStreamer, false);
	}

	Beagle::System::Handle          lRestartSystem = makeSystem(4, {"-OBec.rand.seed=5"});
	Beagle::RandomizerMulti::Handle lRestored = getMulti(*lRestartSystem);
	std::istringstream              lIn(lOut.str());
	Beagle::XML::Document           lDocument(lIn);
	lRestored->readWithSystem(lDocument.getFirstRoot(), *lRestartSystem);
	lRestored->init(*lRestartSystem);  // same seeds: the restored states are kept
	for(unsigned int i = 0; i < 4; ++i) {
		CAPTURE(i);
		const std::string lState = (*lRestored)[i]->getState();
		// A kept value adds a 626th field: threads 1 and 3 made an odd number of normal draws.
		const bool lKept = (std::count(lState.begin(), lState.end(), ',') == 625);
		CHECK(lKept == ((lNormalDraws[i] % 2) == 1));
		const bool lSameState = (lState == (*lMulti)[i]->getState());
		CHECK(lSameState);
		for(unsigned int j = 0; j < 3; ++j) CHECK((*lRestored)[i]->rollGaussian() == (*lMulti)[i]->rollGaussian());
	}
}
#endif // BEAGLE_HAVE_OPENMP
