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

#include <algorithm>
#include <cmath>
#include <cstdint>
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
// Re-recorded in 4.1.0 wave 5 (decision A3, 2026-12-19): a normal draw keeps the
// second value of its Box-Muller pair and returns it at the next normal draw,
// which draws no word. Row 0 is unchanged (the first value of a pair is the
// 4.0.0 value); from row 1 on, odd rows return a kept value and draw two words
// fewer, which shifts the later draws.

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
	{799981516UL, 71UL, 4018109721UL, 0x1.13dfc96513dfdp-1, 0x1.aed1ca5a0ed1dp+2, 0x1.ad4153a81958ap-2, 0x1.cdfaeead3f126p+0, 2UL},
	{2252917204UL, 11UL, 3771485674UL, 0x1.d62c94e1d62c9p-3, 0x1.51872f0891873p+1, 0x1.119eb32ae8f08p-1, -0x1.6c30715707c6fp+1, 7UL},
	{2399554537UL, 94UL, 3343156310UL, 0x1.99fb311b99fb3p-1, 0x1.851c4de4251c5p+2, 0x1.efbffb336061p-1, 0x1.998a564a1fef8p+1, 6UL},
	{2225448249UL, 1UL, 3842306364UL, 0x1.a885f1a3a885fp-1, 0x1.766da494366dap+1, 0x1.a8c1c5827fdfap-1, 0x1.c55e26352fb88p+0, 9UL},
	{2879896008UL, 30UL, 4114104213UL, 0x1.a5abb8c5a5abcp-2, 0x1.4a9ce687ea9cfp+2, 0x1.949590b11edbcp-3, 0x1.330d9b31e40dcp+1, 8UL},
	{1355129329UL, 43UL, 3364310042UL, 0x1.ab540e69ab541p-1, 0x1.24032ea484033p+2, 0x1.2ba29845fb9ap-6, -0x1.5e9f873062e6fp+0, 0UL},
	{3213347012UL, 25UL, 315096729UL, 0x1.caa499a1caa4ap-2, 0x1.3628051c1628p+2, 0x1.d1336e0627afbp-1, -0x1.5745fbd38a82ap+0, 7UL},
	{3879945342UL, 23UL, 4853435748UL, 0x1.0cb281370cb28p-1, 0x1.4c65151c8c651p+1, 0x1.5685135b90548p-4, 0x1.08548034261dbp+1, 0UL},
	{1140514210UL, 10UL, 1120896190UL, 0x1.6646ba5d6646cp-1, 0x1.d3d9911093d99p+1, 0x1.a3296d112029p-4, 0x1.553a78421cdb3p+2, 7UL},
	{4079953217UL, 77UL, 3287733501UL, 0x1.1261039b1261p-1, 0x1.5d05718f1d057p+1, 0x1.53dce448f5347p-1, 0x1.a224bf6b1644ap+0, 5UL},
	{3792995019UL, 7UL, 4885416648UL, 0x1.cabb512dcabb5p-2, 0x1.9923093e59231p+1, 0x1.c8c60873ac4c8p-1, -0x1.521c639488f92p+0, 4UL},
	{2312516455UL, 7UL, 3224713426UL, 0x1.469280c146928p-1, 0x1.8851c1512851cp+2, 0x1.02b160e22059p-3, -0x1.2eda75d66a0d6p+0, 7UL},
	{3225273209UL, 24UL, 3278061020UL, 0x1.1467fa511468p-2, 0x1.1217140872171p+2, 0x1.cab199302daf3p-1, -0x1.259b039508bbp+0, 9UL},
	{50118808UL, 82UL, 492830188UL, 0x1.92eb4db992eb5p-1, 0x1.cfd62901efd62p+2, 0x1.066b76e65ae2p-4, -0x1.4d710087293e2p-1, 9UL},
	{1752934226UL, 86UL, 3276716738UL, 0x1.ce87c28fce87cp-1, 0x1.96e90fe1b6e91p+2, 0x1.25b95153497d8p-1, 0x1.d258c3df4ff98p-4, 5UL},
	{2650617233UL, 42UL, 2485213814UL, 0x1.0dda8f610dda9p-1, 0x1.45c3deb705c3ep+1, 0x1.c59a33ed60f3ep-1, -0x1.b279b4dfad13ep-1, 1UL},
	{3283900085UL, 84UL, 67951712UL, 0x1.137502dd1375p-2, 0x1.c96b7f8d696b8p+2, 0x1.a9d39c6c37a7bp-1, 0x1.584d3bcf25f37p+0, 5UL},
	{4283469031UL, 96UL, 824445069UL, 0x1.64c559a964c56p-1, 0x1.3494661194946p+2, 0x1.0e563275f21dp-4, -0x1.2d131cea81011p+1, 8UL},
	{211760123UL, 9UL, 533739719UL, 0x1.60d379a960d38p-3, 0x1.4cb9292c8cb93p+1, 0x1.95d326835ae1ap-2, 0x1.a6faf656e53dap-1, 8UL},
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

namespace
{

// The seed sequence through which 4.0.0 loaded a state text into std::mt19937:
// the 624 words become the engine's last outputs X(-624)..X(-1), so that its
// next outputs are the block that follows them.
class BlockSeedSequence
{
public:
	typedef std::uint32_t result_type;
	explicit BlockSeedSequence(const std::vector<std::uint32_t>& inWords) :
		mWords(inWords)
	{ }
	template <class OutputIt>
	void generate(OutputIt inBegin, OutputIt inEnd) const
	{
		for(std::size_t i = 0; inBegin != inEnd; ++inBegin, ++i) *inBegin = mWords[i % mWords.size()];
	}
	std::size_t size() const
	{
		return mWords.size();
	}
	template <class OutputIt>
	void param(OutputIt inDest) const
	{
		std::copy(mWords.begin(), mWords.end(), inDest);
	}
private:
	std::vector<std::uint32_t> mWords;
};

// State text of the words inWords (untempered) with a count of inLeft words not yet drawn.
std::string stateText(const std::vector<std::uint32_t>& inWords, unsigned int inLeft)
{
	std::ostringstream lOSS;
	for(std::uint32_t lWord : inWords) lOSS << lWord << ",";
	lOSS << inLeft;
	return lOSS.str();
}

} // namespace

// Since 4.1.0 the randomizer computes MT19937 blocks itself instead of drawing
// them from std::mt19937; the words must stay those of the standard engine.
TEST_CASE("Randomizer: seeding gives the words of std::mt19937, over several blocks")
{
	const unsigned long lSeeds[] = {0UL, 1UL, 5489UL, 4294967295UL, 4294967297UL};
	for(unsigned long lSeed : lSeeds) {
		CAPTURE(lSeed);
		Beagle::Randomizer lRandomizer(lSeed);
		std::mt19937       lEngine(static_cast<std::uint32_t>(lSeed & 0xffffffffUL));
		bool               lSame = true;
		for(unsigned int i = 0; (i < (3 * 624 + 7)) && lSame; ++i) {
			CAPTURE(i);
			lSame = (lRandomizer.getInteger() == lEngine());
			CHECK(lSame);
		}
		lRandomizer.seed(lSeed + 1);
		lEngine.seed(static_cast<std::uint32_t>((lSeed + 1) & 0xffffffffUL));
		for(unsigned int i = 0; (i < (2 * 624 + 1)) && lSame; ++i) {
			CAPTURE(i);
			lSame = (lRandomizer.getInteger() == lEngine());
			CHECK(lSame);
		}
	}
}

TEST_CASE("Randomizer: setState() of any words continues as std::mt19937 loaded with them, as in 4.0.0")
{
	// Arbitrary words, not a state any seed reaches; and the two states that the
	// standard engine corrects (all words 0 but the low 31 bits of the first one).
	std::vector<std::uint32_t> lArbitrary(624);
	std::mt19937               lSource(12345U);
	for(std::uint32_t& lWord : lArbitrary) lWord = static_cast<std::uint32_t>(lSource());
	std::vector<std::uint32_t> lZeros(624, 0U);
	std::vector<std::uint32_t> lLowBits(624, 0U);
	lLowBits[0] = 0x12345678U;
	const std::vector<std::uint32_t>* lCases[] = {&lArbitrary, &lZeros, &lLowBits};
	for(unsigned int c = 0; c < 3; ++c) {
		CAPTURE(c);
		const std::vector<std::uint32_t>& lWords = *lCases[c];
		// "left" 0: the next draw computes the block that follows the words.
		const std::string  lText = stateText(lWords, 0);
		Beagle::Randomizer lRandomizer(7);
		lRandomizer.setState(lText);
		CHECK(lRandomizer.getState() == lText);
		BlockSeedSequence lSequence(lWords);
		std::mt19937      lEngine(lSequence);
		bool              lSame = true;
		for(unsigned int i = 0; (i < (2 * 624 + 3)) && lSame; ++i) {
			CAPTURE(i);
			lSame = (lRandomizer.getInteger() == lEngine());
			CHECK(lSame);
		}
		// "left" 1: the last word of the block, then the same following block.
		Beagle::Randomizer lOneLeft(9);
		lOneLeft.setState(stateText(lWords, 1));
		lOneLeft.getInteger();
		std::mt19937 lEngine2(lSequence);
		for(unsigned int i = 0; (i < 624) && lSame; ++i) {
			CAPTURE(i);
			lSame = (lOneLeft.getInteger() == lEngine2());
			CHECK(lSame);
		}
	}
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

// Box-Muller pairs (4.1.0, wave 5, decision A3): a normal draw uses two words
// u1, u2 and gives two values, r cos(2 pi u2) and r sin(2 pi u2), with
// r = sqrt(-2 ln(1 - u1)). The first is returned (the value 4.0.0 returned), the
// second is kept and returned, scaled, at the next normal draw, which draws no word.

namespace
{

// The standard normal pair that the words inW1, inW2 give (u1 from randDblExc(),
// u2 from randExc(), as in Randomizer::randNorm()).
void boxMullerPair(unsigned long inW1, unsigned long inW2, double& outFirst, double& outSecond)
{
	const double lU1 = (double(inW1) + 0.5) * (1.0 / 4294967296.0);
	const double lU2 = double(inW2) * (1.0 / 4294967296.0);
	const double lR = std::sqrt(-2.0 * std::log(1.0 - lU1));
	const double lPhi = 2.0 * 3.14159265358979323846264338328 * lU2;
	outFirst = lR * std::cos(lPhi);
	outSecond = lR * std::sin(lPhi);
}

// Number of comma-separated fields in a state text.
unsigned int countFields(const std::string& inState)
{
	return static_cast<unsigned int>(std::count(inState.begin(), inState.end(), ',')) + 1;
}

} // namespace

TEST_CASE("Randomizer: a normal draw returns both values of a Box-Muller pair, the second at the next draw")
{
	std::mt19937        lEngine(1);
	const unsigned long lW0 = lEngine(), lW1 = lEngine(), lW2 = lEngine(), lW3 = lEngine();
	double              lZ0, lZ1, lZ2, lZ3;
	boxMullerPair(lW0, lW1, lZ0, lZ1);
	boxMullerPair(lW2, lW3, lZ2, lZ3);

	Beagle::Randomizer lRand(1);
	CHECK(lRand.getGaussian() == doctest::Approx(lZ0).epsilon(1e-14));
	// The second value, scaled by the mean and standard deviation of this call.
	CHECK(lRand.getGaussian(1.0, 2.0) == doctest::Approx(1.0 + 2.0 * lZ1).epsilon(1e-14));
	// Both values used: the next draw takes words 2 and 3.
	CHECK(lRand.rollGaussian(-3.0, 0.5) == doctest::Approx(-3.0 + 0.5 * lZ2).epsilon(1e-14));
	// The cached value does not hold back the other draws: getInteger() takes word 4,
	// and the next normal draw returns the second value of words 2 and 3.
	CHECK(lRand.getInteger() == lEngine());
	CHECK(lRand.getGaussian() == doctest::Approx(lZ3).epsilon(1e-14));
	CHECK(lRand.getInteger() == lEngine());
}

TEST_CASE("Randomizer: getState() and setState() carry the second value of a pair")
{
	Beagle::Randomizer lRand(1);
	// No value kept: the 4.0.0 text, 624 words and the count.
	CHECK(countFields(lRand.getState()) == 625);
	lRand.getGaussian();
	const std::string lState = lRand.getState();
	// A value kept: one more field.
	CHECK(countFields(lState) == 626);

	Beagle::Randomizer lRestored(9);
	lRestored.setState(lState);
	CHECK(lRestored.getState() == lState);
	// Exact equality: the value is written with enough digits to read back the same double.
	for(unsigned int i = 0; i < 5; ++i) {
		CAPTURE(i);
		CHECK(lRestored.getGaussian(0.5, 3.0) == lRand.getGaussian(0.5, 3.0));
		CHECK(lRestored.getInteger() == lRand.getInteger());
	}
	// After an even number of normal draws, no value is kept.
	Beagle::Randomizer lEven(1);
	lEven.getGaussian();
	lEven.getGaussian();
	CHECK(countFields(lEven.getState()) == 625);
}

TEST_CASE("Randomizer: a 4.0.0 state text or seed() drops a kept value, and the next normal draw starts a pair")
{
	const std::map<std::string, std::string> lStates = readRecordedStates();
	Beagle::Randomizer                       lFresh(1);
	const double                             lFirst = lFresh.getGaussian();

	// The recorded 4.0.0 state of seed 1 (no kept value), loaded over a randomizer
	// that holds one.
	Beagle::Randomizer lLoaded(3);
	lLoaded.getGaussian();
	REQUIRE(countFields(lLoaded.getState()) == 626);
	lLoaded.setState(lStates.at("seed1-draws0"));
	CHECK(lLoaded.getState() == lStates.at("seed1-draws0"));
	CHECK(lLoaded.getGaussian() == lFirst);

	Beagle::Randomizer lReseeded(3);
	lReseeded.getGaussian();
	lReseeded.seed(1);
	CHECK(lReseeded.getState() == lStates.at("seed1-draws0"));
	CHECK(lReseeded.getGaussian() == lFirst);
}

TEST_CASE("Randomizer: setState() rejects a kept value that is not a finite number")
{
	const std::map<std::string, std::string> lStates = readRecordedStates();
	Beagle::Randomizer                       lRand(1);
	CHECK_THROWS_AS(lRand.setState(lStates.at("seed1-draws0") + ",abc"), Beagle::RunTimeException);
	CHECK_THROWS_AS(lRand.setState(lStates.at("seed1-draws0") + ",inf"), Beagle::RunTimeException);
	CHECK_THROWS_AS(lRand.setState(lStates.at("seed1-draws0") + ",0.5x"), Beagle::RunTimeException);
	CHECK_NOTHROW(lRand.setState(lStates.at("seed1-draws0") + ",-0.25"));
	CHECK(lRand.getGaussian(1.0, 2.0) == 0.5);
}

TEST_CASE("Randomizer: a milestone written in the middle of a pair restores the kept value")
{
	Beagle::System     lSystem;
	Beagle::Randomizer lOriginal;
	lOriginal.initWithSeed(7UL, lSystem);
	for(unsigned int i = 0; i < 5; ++i) lOriginal.rollGaussian();  // odd: a value is kept
	std::ostringstream lOut;
	{
		Beagle::XML::Streamer lStreamer(lOut);
		lOriginal.write(lStreamer, false);
	}
	// The kept value is the last field of the state text.
	CHECK(lOut.str().find("<Randomizer seed=\"7\">" + lOriginal.getState() + "</Randomizer>") != std::string::npos);

	std::istringstream    lIn(lOut.str());
	Beagle::XML::Document lDocument(lIn);
	Beagle::Randomizer    lRestored;
	lRestored.readWithSystem(lDocument.getFirstRoot(), lSystem);
	lRestored.initWithSeed(7UL, lSystem);  // same seed: the restored state is kept
	for(unsigned int i = 0; i < 7; ++i) {
		CAPTURE(i);
		CHECK(lRestored.rollGaussian(2.0, 0.1) == lOriginal.rollGaussian(2.0, 0.1));
	}
	CHECK(lRestored.getState() == lOriginal.getState());
}
