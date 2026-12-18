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

// Characterization test: the sequence produced by Beagle::Randomizer for a
// fixed seed, as of the 2017 code (Mersenne Twister in PACC::Randomizer).
// The expected values were recorded from the current code (2026-12-11).

#include "doctest.h"

#include <fstream>
#include <map>
#include <random>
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
// Recorded from the PACC 1.4.1 code (2026-12-12). Re-recorded in Phase 10 PR D
// (ruling B1, 2026-12-17): getInteger(5000000000UL) now joins two words per try
// and rejects values above the bound (PACC masked one 32-bit word), so it draws
// other values and uses more words, which shifts every later draw of the rows.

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
	{1791095845UL, 12UL, 491263UL, 0x1.06661c4906662p-3, 0x1.00bf157e20bf1p+2, 0x1.ff823d096472dp-1, 0x1.1d226dc845701p+1, 1UL},
	{799981516UL, 71UL, 4018109721UL, 0x1.13dfc96513dfdp-1, 0x1.aed1ca5a0ed1dp+2, 0x1.ad4153a81958ap-2, -0x1.009d1867aff5bp+1, 2UL},
	{3925436996UL, 87UL, 4897924599UL, 0x1.e0d55bbde0d56p-1, 0x1.bec8f2707ec8fp+1, 0x1.8e8908b33f662p-1, 0x1.070fedfbf2dbep+2, 7UL},
	{1346146623UL, 61UL, 2225448249UL, 0x1.c0b61403c0b61p-1, 0x1.b4ce756114ce7p+2, 0x1.ca09e27510be3p-1, 0x1.6785dad50024p+0, 3UL},
	{729416111UL, 72UL, 2547196999UL, 0x1.af36d60daf36dp-2, 0x1.76ede73856edfp+2, 0x1.ea707f1a5abb8p-1, 0x1.cc8435254a7ccp+0, 4UL},
	{1243949848UL, 43UL, 3364310042UL, 0x1.ab540e69ab541p-1, 0x1.24032ea484033p+2, 0x1.2ba29845fb9ap-6, -0x1.5e9f873062e6fp+0, 0UL},
	{3213347012UL, 25UL, 315096729UL, 0x1.caa499a1caa4ap-2, 0x1.3628051c1628p+2, 0x1.d1336e0627afbp-1, 0x1.2f4ce4601295ep+1, 7UL},
	{513207677UL, 27UL, 4654125369UL, 0x1.5b9054a75b905p-1, 0x1.c56547d0a5655p+2, 0x1.b16a14e91325p-3, 0x1.0c8a72c835a23p-1, 7UL},
	{2509932175UL, 87UL, 1120896190UL, 0x1.6646ba5d6646cp-1, 0x1.d3d9911093d99p+1, 0x1.a3296d112029p-4, 0x1.7bb4a19b34dfep+1, 1UL},
	{2117674829UL, 3UL, 214548472UL, 0x1.87eda9fb87edbp-1, 0x1.4b7ca240eb7cap+2, 0x1.7378e2a7b9c8p-5, -0x1.7ef999d5a7b94p-4, 2UL},
	{4057003596UL, 91UL, 1924060235UL, 0x1.1d3cea611d3cfp-3, 0x1.bd7bc536dd7bdp+2, 0x1.9d6264182a578p-1, -0x1.e932dd1f918e7p-1, 7UL},
	{2801602349UL, 68UL, 3224713426UL, 0x1.469280c146928p-1, 0x1.8851c1512851cp+2, 0x1.02b160e22059p-3, -0x1.2eda75d66a0d6p+0, 7UL},
	{3225273209UL, 24UL, 3278061020UL, 0x1.1467fa511468p-2, 0x1.1217140872171p+2, 0x1.cab199302daf3p-1, 0x1.46d5ab92e9adcp+1, 9UL},
	{50118808UL, 82UL, 492830188UL, 0x1.92eb4db992eb5p-1, 0x1.cfd62901efd62p+2, 0x1.066b76e65ae2p-4, -0x1.4d710087293e2p-1, 9UL},
	{1752934226UL, 86UL, 3276716738UL, 0x1.ce87c28fce87cp-1, 0x1.96e90fe1b6e91p+2, 0x1.25b95153497d8p-1, 0x1.058711e29a986p+0, 1UL},
	{656828586UL, 20UL, 2263697328UL, 0x1.272c8b01272c9p-7, 0x1.bb80605f5b806p+2, 0x1.6b079f16dd81fp-1, 0x1.725c53fd3a1bfp+1, 5UL},
	{2677311316UL, 10UL, 1155350711UL, 0x1.dbdf327bdbdf3p-1, 0x1.aa2441c70a244p+2, 0x1.61bd3da348e86p-1, 0x1.ce86b104b0d21p+2, 9UL},
	{2029264851UL, 25UL, 283468587UL, 0x1.d7c87431d7c87p-3, 0x1.91bf888131bf9p+2, 0x1.043905703f81ep-1, 0x1.1b03c37e8c2ccp+1, 9UL},
	{2228494786UL, 71UL, 4380351813UL, 0x1.95d3269195d32p-2, 0x1.50c6687c90c67p+1, 0x1.b7c4ae0e7e3p-4, 0x1.0e8dc02ede18cp+0, 1UL},
	{1240033649UL, 47UL, 3616495149UL, 0x1.1cff9d5d1cffap-2, 0x1.8f788e684f789p+1, 0x1.de757c477894cp-3, 0x1.fb5aedc75bfaep-3, 4UL},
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

TEST_CASE("Randomizer::rollInteger: a span of 2^32 or more reaches values above 2^32")
{
	// Before PR D of Phase 10, a span of 2^32 or more masked one 32-bit word, so
	// that values above 2^32 - 1 never occurred (ruling B1).
	Beagle::Randomizer  lRand(1);
	const unsigned long lUpper = (1UL << 40);
	bool                lAbove = false;
	for(unsigned int i = 0; i < 64; ++i) {
		const unsigned long lValue = lRand.rollInteger(0, lUpper);
		CHECK(lValue <= lUpper);
		if(lValue > 0xFFFFFFFFUL) lAbove = true;
	}
	CHECK(lAbove);
}

TEST_CASE("Randomizer::getInteger(n) for n of 2^32 or more joins two words and rejects values above n")
{
	// The reference: MTRand's rejection with the mask 2^k - 1 of n, one try being
	// two words of the Mersenne Twister, the first one giving the high 32 bits.
	// Beagle::Randomizer seeded with s gives the words of std::mt19937 seeded with s.
	const unsigned long lBound = 5000000000UL;
	const unsigned long lMask = (1UL << 33) - 1;
	Beagle::Randomizer  lRand(1);
	std::mt19937        lEngine(1);
	for(unsigned int i = 0; i < 200; ++i) {
		unsigned long lExpected;
		do {
			const unsigned long lHigh = lEngine();
			lExpected = ((lHigh << 32) | lEngine()) & lMask;
		} while(lExpected > lBound);
		CAPTURE(i);
		CHECK(lRand.getInteger(lBound) == lExpected);
	}
	// Both generators have used the same number of words.
	CHECK(lRand.getInteger() == lEngine());
}

TEST_CASE("Randomizer::rollInteger: a span below 2^32 draws one word per try, as MTRand")
{
	// The reference: MTRand's rejection with the mask 2^k - 1 of the span, one
	// word per try; unchanged by the fix of wide spans.
	Beagle::Randomizer lRand(5);
	std::mt19937       lEngine(5);
	for(unsigned int i = 0; i < 200; ++i) {
		unsigned long lExpected;
		do
			lExpected = lEngine() & 1023UL;
		while(lExpected > 997UL);
		CAPTURE(i);
		CHECK(lRand.rollInteger(3, 1000) == lExpected + 3);
	}
	CHECK(lRand.getInteger() == lEngine());
}
