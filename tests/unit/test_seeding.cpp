// Per-thread seeding of the OpenMP randomizers (Phase 8b). Thread 0 uses the
// registered seed, thread i > 0 a seed derived from it (SplitMix64), so that
// one ec.rand.seed value fixes every thread's stream. The golden values were
// computed from the SplitMix64 definition (2026-12-14).

#include "doctest.h"

#include "Beagle/Core.hpp"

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
		{2743714650UL, 2476160760UL,  275497287UL},
		{2951840192UL,  323015604UL, 1193762419UL},
		{ 459615264UL, 3690365641UL, 2993848809UL}
	};
	for(unsigned int m=0; m<4; ++m) {
		for(unsigned int t=1; t<4; ++t) {
			CAPTURE(m);
			CAPTURE(t);
			CHECK(Beagle::deriveThreadSeed(lMasters[m], t) == lExpected[m][t-1]);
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
	for(unsigned long lMaster=0; lMaster<64; ++lMaster) {
		for(unsigned int t=1; t<64; ++t) {
			const unsigned long lSeed = Beagle::deriveThreadSeed(lMaster, t);
			CHECK(lSeed != 0);
			CHECK(lSeed <= 0xffffffffUL);
		}
	}
}

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>

namespace {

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
	for(unsigned int i=0; i<inSeeds.size(); ++i) {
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
	const int lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeSystem(4, {"-OBec.rand.seed=5"});
	omp_set_num_threads(lSavedThreads);
	checkSeeds(*lSystem, {5UL, 2743714650UL, 2476160760UL, 275497287UL});
	// The register keeps the value as given.
	const Beagle::ULongArray lRegistered = getRegisteredSeed(*lSystem);
	REQUIRE(lRegistered.size() == 1);
	CHECK(lRegistered[0] == 5UL);
}

TEST_CASE("RandomizerMulti: with one thread, the seed is used as is")
{
	const int lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeSystem(1, {"-OBec.rand.seed=5"});
	omp_set_num_threads(lSavedThreads);
	checkSeeds(*lSystem, {5UL});
}

TEST_CASE("RandomizerMulti: one seed per thread is used as given")
{
	const int lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeSystem(4, {"-OBec.rand.seed=11/12/13/14"});
	omp_set_num_threads(lSavedThreads);
	checkSeeds(*lSystem, {11UL, 12UL, 13UL, 14UL});
	CHECK(getRegisteredSeed(*lSystem).size() == 4);
}

TEST_CASE("RandomizerMulti: a seed list of another length is an error naming both counts")
{
	const int lSavedThreads = omp_get_max_threads();
	std::string lMessage;
	try {
		makeSystem(4, {"-OBec.rand.seed=11/12"});
	} catch(const Beagle::Exception& inException) {
		lMessage = inException.what();
	}
	omp_set_num_threads(lSavedThreads);
	CAPTURE(lMessage);
	CHECK(lMessage.find("2 values") != std::string::npos);
	CHECK(lMessage.find("4 threads") != std::string::npos);
}

TEST_CASE("RandomizerMulti: seed 0 draws one master seed, kept in the register")
{
	const int lSavedThreads = omp_get_max_threads();
	Beagle::System::Handle lSystem = makeSystem(4, {"-OBec.rand.seed=0"});
	omp_set_num_threads(lSavedThreads);
	const Beagle::ULongArray lRegistered = getRegisteredSeed(*lSystem);
	REQUIRE(lRegistered.size() == 1);
	const unsigned long lMaster = lRegistered[0];
	CHECK(lMaster != 0);
	std::vector<unsigned long> lSeeds;
	for(unsigned int i=0; i<4; ++i) lSeeds.push_back(Beagle::deriveThreadSeed(lMaster, i));
	checkSeeds(*lSystem, lSeeds);
}
#endif // BEAGLE_HAVE_OPENMP
