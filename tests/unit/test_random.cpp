// Characterization test: the sequence produced by Beagle::Randomizer for a
// fixed seed, as of the 2017 code (Mersenne Twister in PACC::Randomizer).
// The expected values were recorded from the current code (2026-12-11).

#include "doctest.h"

#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "Beagle/Core.hpp"

TEST_CASE("Randomizer: seed 1 gives the recorded first 5 doubles and 5 integers in [0,100)")
{
	Beagle::Randomizer lRandomizer(1);

	// rollUniform() draws in [0,1); exact equality, the values are recorded bit for bit.
	const double lDoubles[5] = {
		0.41702199843712151,
		0.99718480813317001,
		0.72032448928803205,
		0.93255736120045185,
		0.00011438108049333096};
	for(unsigned int i = 0; i < 5; ++i) {
		CAPTURE(i);
		CHECK(lRandomizer.rollUniform() == lDoubles[i]);
	}

	// rollInteger(0,99) draws in [0,99], that is [0,100).
	const unsigned long lIntegers[5] = {9, 75, 5, 79, 64};
	for(unsigned int i = 0; i < 5; ++i) {
		CAPTURE(i);
		CHECK(lRandomizer.rollInteger(0, 99) == lIntegers[i]);
	}
}

// Characterization test: the permutation Beagle::randomShuffle produces (the
// libstdc++ std::random_shuffle order), with the Randomizer passed the way
// library code passes it (see Beagle/EC/CrossoverOp.cpp).
TEST_CASE("randomShuffle: seed 1 gives the recorded permutation of 0..9")
{
	Beagle::Randomizer        lRandomizer(1);
	std::vector<unsigned int> lValues;
	for(unsigned int i = 0; i < 10; ++i) lValues.push_back(i);

	Beagle::randomShuffle(lValues.begin(), lValues.end(), lRandomizer);

	// Recorded from the current code (2026-12-11); the draws lRandomizer(k)
	// for k = 2..10 are 1 0 0 1 3 5 7 0 0.
	const std::vector<unsigned int> lExpected = {9, 4, 0, 5, 1, 6, 2, 7, 3, 8};
	CHECK(lValues == lExpected);
}

// Characterization tests pinning every public draw of Beagle::Randomizer and
// its state text, before the PACC::Randomizer base is replaced (Phase 4).
// Recorded from the PACC 1.4.1 code (2026-12-12).

namespace
{

struct DrawRow
{
	unsigned long mInteger;     // getInteger()
	unsigned long mInteger99;   // getInteger(99)
	unsigned long mIntegerBig;  // getInteger(5000000000UL), a bound above 2^32
	double        mFloat;              // getFloat()
	double        mFloatRange;         // getFloat(2.5,7.5)
	double        mFloat53;            // getFloat53()
	double        mGaussian;           // getGaussian(1.0,2.0)
	unsigned long mCall10;      // operator()(10)
};

// One row per round of the eight draws above, in that order.
const DrawRow kDrawRows[20] = {
	{1791095845UL, 12UL, 4005303368UL, 0x1.dfbfc001dfbfcp-14, 0x1.91ffe8d6d1fffp+1, 0x1.3596ab7fe08f4p-2, 0x1.192e53cdcaeaep+0, 0UL},
	{1703301249UL, 76UL, 1666063943UL, 0x1.61daabb561dabp-2, 0x1.7651987bd6519p+2, 0x1.964a3677bfbe8p-2, 0x1.35306ef17b786p+1, 5UL},
	{2942995346UL, 84UL, 878115723UL, 0x1.c61883f1c6188p-2, 0x1.b8ff616598ff6p+2, 0x1.d62c940702df8p-3, -0x1.7ae135b3228d2p-3, 4UL},
	{1792310487UL, 87UL, 2399554537UL, 0x1.b9090bc5b9091p-2, 0x1.99d8fee9d9d9p+1, 0x1.e0d55b8cadb1dp-1, 0x1.0b4ea575bf9d9p+1, 9UL},
	{4158651785UL, 7UL, 1346146623UL, 0x1.7c1cb3d17c1cbp-4, 0x1.7d8b119c5d8b1p+2, 0x1.094b4a7816c28p-1, 0x1.0a0625ec637f9p+2, 1UL},
	{365262088UL, 88UL, 167739021UL, 0x1.179a69cd179a7p-2, 0x1.acb10435ecb1p+1, 0x1.e551ff8337c9p-5, 0x1.b6eefe71f2fa5p+1, 7UL},
	{1808643459UL, 70UL, 4114104213UL, 0x1.a5abb8c5a5abcp-2, 0x1.4a9ce687ea9cfp+2, 0x1.949590b11edbcp-3, 0x1.5a50c44b72421p-2, 4UL},
	{1771840848UL, 41UL, 2680188370UL, 0x1.fa4c001ffa4cp-1, 0x1.73674750d3675p+2, 0x1.7f0f91931a8cp-1, -0x1.0fa9bff81e4fbp-1, 7UL},
	{954017671UL, 26UL, 315096729UL, 0x1.caa499a1caa4ap-2, 0x1.3628051c1628p+2, 0x1.d1336e0627afbp-1, 0x1.2f4ce4601295ep+1, 7UL},
	{513207677UL, 27UL, 83180453UL, 0x1.5685139156851p-4, 0x1.793a34e8993a3p+2, 0x1.d56ed94d8b50ap-1, 0x1.249c7ea687befp-1, 7UL},
	{2509932175UL, 87UL, 2465816345UL, 0x1.3a561f8f3a562p-1, 0x1.9de8025fdde8p+1, 0x1.e9bf0aa5b72e9p-1, 0x1.08c077e4fc0ecp-1, 0UL},
	{439523032UL, 23UL, 1778356919UL, 0x1.e65e4a83e65e5p-1, 0x1.7e3542ce1e354p+2, 0x1.f8e49d3503d38p-2, 0x1.afb3785087a24p+1, 6UL},
	{2850976308UL, 85UL, 2211431878UL, 0x1.95b5ec0595b5fp-1, 0x1.ce4533e02e453p+2, 0x1.e843f4b143c4p-6, 0x1.19d9ab7af93c8p+2, 8UL},
	{1924060235UL, 76UL, 3831694379UL, 0x1.9d6264299d626p-1, 0x1.18d3b5a5f8d3cp+2, 0x1.973898c4eb19ap-2, 0x1.3ab1def9f931cp-2, 4UL},
	{1551604281UL, 82UL, 2739486816UL, 0x1.73b6021b73b6p-1, 0x1.90d76e1950d77p+1, 0x1.c440b22c2c4fdp-1, -0x1.59c74d85642f7p-1, 9UL},
	{1520156824UL, 74UL, 3278061020UL, 0x1.1467fa511468p-2, 0x1.1217140872171p+2, 0x1.cab199302daf3p-1, 0x1.46d5ab92e9adcp+1, 9UL},
	{50118808UL, 82UL, 2139362163UL, 0x1.3e4ee6c33e4eep-1, 0x1.6f3a15452f3a1p+1, 0x1.d5ffdf92eb4d8p-4, 0x1.5fc72c716324bp+2, 6UL},
	{2484164448UL, 82UL, 1631242710UL, 0x1.e56e6631e56e6p-3, 0x1.9422697374226p+2, 0x1.ce87c2b161cffp-1, 0x1.5fc699ca8021fp-3, 5UL},
	{2650617233UL, 42UL, 1402929172UL, 0x1.2842b4ed2842bp-1, 0x1.48a8999ca8a8ap+2, 0x1.272c8e2cd19cp-7, -0x1.ec3d6ae15664cp-1, 2UL},
	{3902128737UL, 53UL, 2677311316UL, 0x1.de9c3029de9c3p-2, 0x1.4a2026f00a202p+1, 0x1.137502f6f7cc8p-2, -0x1.7afeb57b46d92p-2, 5UL},
};

void checkDrawRows(Beagle::Randomizer& ioRandomizer)
{
	for(unsigned int i = 0; i < 20; ++i) {
		CAPTURE(i);
		const DrawRow& lRow = kDrawRows[i];
		CHECK(ioRandomizer.getInteger() == lRow.mInteger);
		CHECK(ioRandomizer.getInteger(99UL) == lRow.mInteger99);
		CHECK(ioRandomizer.getInteger(5000000000UL) == lRow.mIntegerBig);
		CHECK(ioRandomizer.getFloat() == lRow.mFloat);
		// inLow+x*(inHigh-inLow) and the Box-Muller formula may be contracted
		// into fused multiply-adds or not depending on compiler and
		// optimization level (clang -O2 and g++ -O0 differ in the last bit on
		// arm64), so these two are compared to a relative 1e-14. The integer
		// draws they consume are pinned exactly by the columns around them.
		CHECK(ioRandomizer.getFloat(2.5, 7.5) == doctest::Approx(lRow.mFloatRange).epsilon(1e-14));
		CHECK(ioRandomizer.getFloat53() == lRow.mFloat53);
		CHECK(ioRandomizer.getGaussian(1.0, 2.0) == doctest::Approx(lRow.mGaussian).epsilon(1e-14));
		CHECK(ioRandomizer(10) == lRow.mCall10);
	}
}

// Reads tests/data/randomizer-states.txt: one "<label> <state>" per line,
// where the label is seed<S>-draws<N>, the state getState() returned after
// N calls to getInteger() on a Randomizer seeded with S.
std::map<std::string, std::string> readRecordedStates()
{
	std::map<std::string, std::string> lStates;
	std::ifstream                      lFile(BEAGLE_TEST_DATA_DIR "/randomizer-states.txt");
	std::string                        lLabel, lState;
	while(lFile >> lLabel >> lState) lStates[lLabel] = lState;
	return lStates;
}

} // namespace

TEST_CASE("Randomizer: seeds 1 and 4294967297 give the recorded draws of every public method")
{
	// MTRand keeps the low 32 bits of the seed, so 4294967297 (2^32+1)
	// gives exactly the sequence of seed 1.
	Beagle::Randomizer lRandomizer1(1);
	checkDrawRows(lRandomizer1);
	Beagle::Randomizer lRandomizerBig(4294967297UL);
	checkDrawRows(lRandomizerBig);
}

TEST_CASE("Randomizer: getState() gives the recorded text after 0, 1, 623, 624, 625, 700, 1248 and 1249 draws")
{
	const std::map<std::string, std::string> lStates = readRecordedStates();
	REQUIRE(lStates.size() == 9);
	// The text is the 624 words of MTRand's current block then its "left"
	// count, comma separated: "left" is 624 right after seeding, 0 after
	// 624 draws, and 623 again after the 625th draw reloads the block.
	CHECK(lStates.at("seed1-draws0").substr(lStates.at("seed1-draws0").size() - 4) == ",624");
	CHECK(lStates.at("seed1-draws624").substr(lStates.at("seed1-draws624").size() - 2) == ",0");
	const unsigned int lDraws[] = {0, 1, 623, 624, 625, 700, 1248, 1249};
	Beagle::Randomizer lRandomizer(1);
	unsigned int       lDone = 0;
	for(unsigned int lTarget : lDraws) {
		for(; lDone < lTarget; ++lDone) lRandomizer.getInteger();
		CAPTURE(lTarget);
		CHECK(lRandomizer.getState() == lStates.at("seed1-draws" + std::to_string(lTarget)));
	}
	Beagle::Randomizer lRandomizerBig(4294967297UL);
	CHECK(lRandomizerBig.getState() == lStates.at("seed4294967297-draws0"));
}

TEST_CASE("Randomizer: setState() of a recorded state gives the recorded next integers and states")
{
	const std::map<std::string, std::string> lStates = readRecordedStates();
	REQUIRE(lStates.size() == 9);

	// The state after 700 draws, restored into a fresh randomizer.
	Beagle::Randomizer lRandomizer(7);
	lRandomizer.setState(lStates.at("seed1-draws700"));
	const unsigned long lNext[20] = {
		3308150152UL, 4164247848UL, 3142750405UL, 1305147909UL, 1115396103UL,
		1347569102UL, 1104104229UL, 972645225UL, 2715722062UL, 2887654945UL,
		1483041307UL, 3345445555UL, 3421322317UL, 2201865246UL, 1916183467UL,
		2642542766UL, 3361883145UL, 196113219UL, 4254043907UL, 1915982787UL};
	for(unsigned int i = 0; i < 20; ++i) {
		CAPTURE(i);
		CHECK(lRandomizer.getInteger() == lNext[i]);
	}

	// Every recorded state reads back to the same text.
	for(const auto& lEntry : lStates) {
		CAPTURE(lEntry.first);
		Beagle::Randomizer lFresh(3);
		lFresh.setState(lEntry.second);
		CHECK(lFresh.getState() == lEntry.second);
	}

	// From a restored state, drawing continues the original sequence, across
	// block reloads and from both forms of a block boundary ("left" 624 and 0).
	const unsigned int lPairs[][2] = {{0, 1}, {0, 624}, {0, 625}, {1, 623}, {624, 625}, {625, 700}, {700, 1248}, {1248, 1249}, {624, 1249}};
	for(const auto& lPair : lPairs) {
		CAPTURE(lPair[0]);
		CAPTURE(lPair[1]);
		Beagle::Randomizer lRestored(5);
		lRestored.setState(lStates.at("seed1-draws" + std::to_string(lPair[0])));
		for(unsigned int i = lPair[0]; i < lPair[1]; ++i) lRestored.getInteger();
		CHECK(lRestored.getState() == lStates.at("seed1-draws" + std::to_string(lPair[1])));
	}
}

TEST_CASE("Randomizer: a component written before init() carries the first state word as its seed")
{
	// The constructor sets mSeed to the first word of MTRand's state after
	// seeding (2017 behaviour); writeContent() writes it and the state text.
	const std::map<std::string, std::string> lStates = readRecordedStates();
	Beagle::Randomizer                       lRandomizer(1);
	std::ostringstream                       lOSS;
	Beagle::XML::Streamer                    lStreamer(lOSS);
	lRandomizer.write(lStreamer, false);
	const std::string lXML = lOSS.str();
	CHECK(lXML.find("<Randomizer seed=\"2629073562\">") != std::string::npos);
	CHECK(lXML.find(lStates.at("seed1-draws0")) != std::string::npos);
}

TEST_CASE("Randomizer: seed() updates the seed that writeContent() saves")
{
	// New in 4.0: seed() is public and sets the saved seed. Before, it left the
	// first state word set by the constructor, so a component seeded this way
	// was written with another seed and the state of that other seed.
	Beagle::Randomizer lRandomizer;
	lRandomizer.seed(42);
	std::ostringstream    lOSS;
	Beagle::XML::Streamer lStreamer(lOSS);
	lRandomizer.write(lStreamer, false);
	const std::string lXML = lOSS.str();
	CHECK(lXML.find("<Randomizer seed=\"42\">") != std::string::npos);
	CHECK(lXML.find(lRandomizer.getState()) != std::string::npos);

	// The saved state restores the same next draws.
	Beagle::Randomizer lRestored;
	lRestored.setState(lRandomizer.getState());
	for(int i = 0; i < 10; ++i) CHECK(lRestored.getInteger() == lRandomizer.getInteger());

	// A seed of zero is saved as zero (no state text), as init() reads it.
	Beagle::Randomizer lZero(5);
	lZero.seed(0);
	std::ostringstream    lOSSZero;
	Beagle::XML::Streamer lStreamerZero(lOSSZero);
	lZero.write(lStreamerZero, false);
	CHECK(lOSSZero.str().find("<Randomizer seed=\"0\"") != std::string::npos);
}

TEST_CASE("Randomizer: setState() rejects a text without 624 words and a count of at most 624")
{
	// New in 4.0 (std::mt19937 port): PACC left the generator in an undefined state.
	const std::map<std::string, std::string> lStates = readRecordedStates();
	Beagle::Randomizer                       lRandomizer(1);
	CHECK_THROWS_AS(lRandomizer.setState("1,2,3"), Beagle::RunTimeException);
	std::string lTooLarge = lStates.at("seed1-draws0");
	lTooLarge.replace(lTooLarge.size() - 3, 3, "625");
	CHECK_THROWS_AS(lRandomizer.setState(lTooLarge), Beagle::RunTimeException);
}

TEST_CASE("Randomizer: readWithSystem of a nonzero seed without state throws an IOException")
{
	// The check for a missing state child dereferenced the null child iterator to
	// build the message (a crash in Release, ledger coreA-01).
	std::istringstream     lISS("<Beagle><Randomizer seed=\"5\"/></Beagle>");
	Beagle::XML::Document  lDocument(lISS);
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Randomizer     lRandomizer;
	CHECK_THROWS_AS(lRandomizer.readWithSystem(lDocument.getFirstDataTag()->getFirstChild(), *lSystem),
	                Beagle::IOException);
}
