/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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

/*!
 *  \file   Beagle/Core/Randomizer.cpp
 *  \brief  Source code of class Randomizer.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <atomic>
#include <climits>
#include <cmath>
#include <locale>
#include <sstream>

using namespace std;
using namespace Beagle;


namespace
{

// MTRand's tempering of a word (MTRand.hpp lines 207-212); std::mt19937 applies the
// same, with the same constants.
std::uint32_t temper(std::uint32_t inWord)
{
	std::uint32_t s1 = inWord;
	s1 ^= (s1 >> 11);
	s1 ^= (s1 << 7) & 0x9d2c5680UL;
	s1 ^= (s1 << 15) & 0xefc60000UL;
	return (s1 ^ (s1 >> 18));
}

// Inverse of x ^= (x >> inShift): each pass recovers inShift more top bits.
std::uint32_t undoShiftRightXor(std::uint32_t inValue, unsigned int inShift)
{
	std::uint32_t lResult = inValue;
	for(unsigned int lBits = inShift; lBits < 32; lBits += inShift) lResult = inValue ^ (lResult >> inShift);
	return lResult;
}

// Inverse of x ^= (x << inShift) & inMask: each pass recovers inShift more low bits.
std::uint32_t undoShiftLeftXor(std::uint32_t inValue, unsigned int inShift, std::uint32_t inMask)
{
	std::uint32_t lResult = inValue;
	for(unsigned int lBits = inShift; lBits < 32; lBits += inShift) lResult = inValue ^ ((lResult << inShift) & inMask);
	return lResult;
}

// Inverse of temper(): the untempered word, as MTRand keeps it in its state.
std::uint32_t untemper(std::uint32_t inOutput)
{
	std::uint32_t lWord = undoShiftRightXor(inOutput, 18);
	lWord = undoShiftLeftXor(lWord, 15, 0xefc60000UL);
	lWord = undoShiftLeftXor(lWord, 7, 0x9d2c5680UL);
	return undoShiftRightXor(lWord, 11);
}

// One step of the MT19937 recurrence (MTRand::twist(), MTRand.hpp lines 179-182):
// the new word from the word inM positions ahead, the top bit of inS0 and the low
// 31 bits of inS1.
inline std::uint32_t twist(std::uint32_t inM, std::uint32_t inS0, std::uint32_t inS1)
{
	return inM ^ (((inS0 & 0x80000000U) | (inS1 & 0x7fffffffU)) >> 1) ^ ((0U - (inS1 & 1U)) & 0x9908b0dfU);
}

}


/*!
 *  \brief Constructs a randomizer, named "Randomizer", seeded with \p inSeed.
 *  \param inSeed Seed of the generator until init() reseeds it; 0 is used as is
 *    here (it means "draw a seed" only as a register value).
 *
 *  As in the 2017 code, the seed member starts as the first word of MTRand's state after
 *  seeding (not \c inSeed); init() replaces it with the registered or a random seed.
 */
Randomizer::Randomizer(unsigned long inSeed) :
	Component("Randomizer"),
	mLeft(0),
	mGaussian(0.0),
	mHasGaussian(false),
	mRegisteredSeed(NULL),
	mSeed(0)
{
	seed(inSeed);
	mSeed = mState[0];
}


/*!
 *  \brief Seeds the generator, as MTRand::seed(uint32) (MTRand.hpp lines 235-240).
 *  \param inSeed Seed; only its low 32 bits are used, as in MTRand::initialize().
 *
 *  MTRand runs the standard MT19937 initialization (the one of std::mt19937::seed())
 *  on its state array, then reloads: its state holds the first output block. This
 *  method does the same on mState.
 *
 *  The seed saved by writeContent() and compared by init() is set to \c inSeed as given,
 *  not masked, as init() already keeps the full value it draws or reads. (The
 *  constructor then replaces it with the first state word, see above.) A kept
 *  normal value (second value of a Box-Muller pair) is dropped, so that the
 *  sequence of a seed does not depend on earlier draws.
 */
void Randomizer::seed(unsigned long inSeed)
{
	mState[0] = static_cast<std::uint32_t>(inSeed & 0xffffffffUL);
	for(std::uint32_t i = 1; i < std::uint32_t(N); ++i)
		mState[i] = 1812433253U * (mState[i - 1] ^ (mState[i - 1] >> 30)) + i;
	reload();
	mSeed = inSeed;
	mHasGaussian = false;
	mGaussian = 0.0;
}


/*!
 *  \brief Computes MTRand's next block of 624 words (MTRand::reload(), MTRand.hpp lines 321-334).
 *
 *  Replaces each word of mState by the MT19937 recurrence, in MTRand's three
 *  loops (the words whose partner \f$i + 397\f$ is in the old block, those whose
 *  partner wraps to the new block, and the last word, which pairs with the new
 *  first word), then tempers the new words into mBlock and sets mLeft to 624. The
 *  words are those std::mt19937 would output next.
 */
void Randomizer::reload()
{
	constexpr unsigned int lN = N;    // words in a block
	constexpr unsigned int lM = 397;  // offset of the partner word (MTRand::M)
	std::uint32_t*         p = mState;
	unsigned int           i = 0;
	for(; i < lN - lM; ++i) p[i] = twist(p[i + lM], p[i], p[i + 1]);
	for(; i < lN - 1; ++i) p[i] = twist(p[i + lM - lN], p[i], p[i + 1]);
	p[lN - 1] = twist(p[lM - 1], p[lN - 1], p[0]);
	for(i = 0; i < lN; ++i) mBlock[i] = temper(p[i]);
	mLeft = lN;
}


/*!
 *  \brief Returns the state of the generator, in the text format of PACC::Randomizer.
 *  \return The 624 untempered words of MTRand's current block, then the number of
 *    them not yet drawn, separated by commas (PACC/Util/Randomizer.cpp,
 *    Randomizer::getState()); then, if a normal value is kept (the second value of
 *    a Box-Muller pair, since 4.1.0), a comma and that value with 17 significant
 *    digits, in the classic locale. setState() restores it.
 */
string Randomizer::getState() const
{
	ostringstream lStream;
	lStream.imbue(std::locale::classic());
	for(unsigned int i = 0; i < N; ++i) lStream << untemper(mBlock[i]) << ",";
	lStream << mLeft;
	if(mHasGaussian) {
		lStream.precision(17);
		lStream << "," << mGaussian;
	}
	return lStream.str();
}


/*!
 *  \brief Sets the state of the generator from the text format of PACC::Randomizer.
 *  \param inState State text, as getState(), 4.0.0 and the 2017 code write it.
 *  \throw Beagle::RunTimeException If the text cannot be parsed, the count of
 *    words not yet drawn exceeds 624, or a kept normal value is given that is
 *    not a finite number. The generator is unchanged then.
 *
 *  Parsed as PACC::Randomizer::setState() did: each word followed by one separator
 *  character, then the count of words not yet drawn. The words go into mState
 *  and, tempered, into mBlock; if they are all 0 but for the low 31 bits of the
 *  first word, the top bit of mState[0] is set, as std::mt19937 does (see the
 *  class description). If the count is followed by a comma, the rest of the text
 *  (surrounding white space aside) is the kept normal value (since 4.1.0);
 *  otherwise no value is kept, so that the next normal draw starts a new
 *  Box-Muller pair, and any other text after the count is ignored, as before.
 *  The seed is not changed.
 */
void Randomizer::setState(const string& inState)
{
	Beagle_StackTraceBeginM();
	istringstream lStream(inState);
	lStream.imbue(std::locale::classic());
	std::uint32_t lWords[N];
	for(unsigned int i = 0; i < N; ++i) {
		unsigned long lWord = 0;
		lStream >> lWord;
		lStream.get();
		lWords[i] = static_cast<std::uint32_t>(lWord & 0xffffffffUL);
	}
	unsigned long lLeft = 0;
	lStream >> lLeft;
	if(lStream.fail() || (lLeft > N)) {
		throw Beagle_RunTimeExceptionM(std::string("invalid randomizer state: expected ") +
		                               uint2str(N) + " words and a count of at most " + uint2str(N));
	}
	// The kept normal value, the optional 626th field.
	bool   lHasGaussian = false;
	double lGaussian = 0.0;
	if(lStream.peek() == ',') {
		lStream.get();
		lStream >> lGaussian;
		const bool lRead = !lStream.fail();
		if(lRead) lStream >> std::ws;
		if(!lRead || !lStream.eof() || !std::isfinite(lGaussian))
			throw Beagle_RunTimeExceptionM("invalid randomizer state: the field after the count of words not yet drawn must be a finite number (the kept normal value)");
		lHasGaussian = true;
	}
	bool lAllZero = (lWords[0] & 0x80000000U) == 0;
	for(unsigned int i = 0; i < N; ++i) {
		mState[i] = lWords[i];
		mBlock[i] = temper(lWords[i]);
		if((i > 0) && (lWords[i] != 0)) lAllZero = false;
	}
	// The rule of std::mersenne_twister_engine::seed(q), into which 4.0.0 loaded
	// the words: a state that would generate only zeros gets its top bit set.
	if(lAllZero) mState[0] |= 0x80000000U;
	mLeft = lLeft;
	mGaussian = lGaussian;
	mHasGaussian = lHasGaussian;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Makes a seed from a time and a clock value (MTRand::hash(), MTRand.hpp lines 337-360).
 *  \param t Calendar time, from time().
 *  \param c Processor time, from clock().
 *  \return A hash of the bytes of \p t and \p c, plus a process-wide counter
 *    incremented at each call, so that two calls in the same clock tick differ.
 */
unsigned long Randomizer::hash(std::time_t t, std::clock_t c)
{
	// Get a uint32 from t and c
	// Better than uint32(x) in case x is floating point in [0,1]
	// Based on code by Lawrence Kirby (fred@genesis.demon.co.uk)

	static std::atomic<unsigned long> differ(0);  // guarantee time-based seeds will change

	unsigned long  h1 = 0;
	unsigned char* p = (unsigned char*)&t;
	for(size_t i = 0; i < sizeof(t); ++i) {
		h1 *= UCHAR_MAX + 2U;
		h1 += p[i];
	}
	unsigned long h2 = 0;
	p = (unsigned char*)&c;
	for(size_t j = 0; j < sizeof(c); ++j) {
		h2 *= UCHAR_MAX + 2U;
		h2 += p[j];
	}
	return (h1 + differ.fetch_add(1, std::memory_order_relaxed)) ^ h2;
}


/*!
 *  \brief Draws a seed from /dev/urandom or, where it is not available, from the time.
 *  \return The seed drawn, never 0.
 *
 *  With \c BEAGLE_HAVE_DEV_URANDOM, reads a whole \c unsigned \c long from
 *  /dev/urandom, up to 8 times while it reads 0; if the device cannot be read,
 *  or gives 0 eight times, the seed is made by hash() from the time and the
 *  clock, again until it is not 0. The value may exceed 32 bits; seed() uses
 *  its low 32 bits.
 */
unsigned long Randomizer::drawSeed()
{
	Beagle_StackTraceBeginM();
	// A seed of 0 means "draw one", so the result is never 0: a draw of 0 is
	// repeated, and a failed read of /dev/urandom falls back to the time.
	unsigned long lSeed = 0;
#ifdef BEAGLE_HAVE_DEV_URANDOM
	std::ifstream lURandom("/dev/urandom", std::ios::binary);
	for(unsigned int lTry = 0; (lSeed == 0) && (lTry < 8); ++lTry) {
		unsigned long lDrawn = 0;
		lURandom.read((char*)&lDrawn, sizeof(unsigned long));
		if(lURandom.good())
			lSeed = lDrawn;
		else
			break;
	}
	lURandom.close();
#endif // BEAGLE_HAVE_DEV_URANDOM
	for(unsigned long lSalt = 0; lSeed == 0; ++lSalt) lSeed = hash(time(NULL), clock() + lSalt);
	return lSeed;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Seeds the randomizer from `ec.rand.seed` (builds without OpenMP).
 *  \param ioSystem Evolutionary system; its logger receives the seed used.
 *  \throw Beagle::RunTimeException If `ec.rand.seed` is not registered as a single
 *    value: registerParams() was not called, or the build uses OpenMP, where
 *    Beagle::RandomizerMulti owns the key and seeds each thread's randomizer with
 *    initWithSeed().
 *
 *  Three cases:
 *  - the register value is 0: a seed is drawn with drawSeed(), the generator
 *    is seeded with it, and it is written back to the register, so that the
 *    logged value reruns the run;
 *  - the value differs from the seed held: the generator is reseeded with it;
 *  - the value equals the seed held, as after a milestone written with that
 *    seed was read: the generator keeps its state, and the run continues the
 *    sequence where the milestone left it.
 *  The seed used is logged at the basic level.
 */
void Randomizer::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if(mRegisteredSeed.getPointer() == NULL)
		throw Beagle_RunTimeExceptionM("ec.rand.seed is not registered as a single value: in an OpenMP build, RandomizerMulti owns it and seeds its randomizers itself; otherwise call registerParams before init");
	if(mRegisteredSeed->getWrappedValue() == 0) {
		mSeed = drawSeed();
		seed(mSeed);
		mRegisteredSeed->getWrappedValue() = mSeed;
	} else if(mRegisteredSeed->getWrappedValue() != mSeed) {
		seed(mRegisteredSeed->getWrappedValue());
		mSeed = mRegisteredSeed->getWrappedValue();
	}
	Beagle_LogBasicM(
		ioSystem.getLogger(),
		std::string("Randomizer seed used: ") + uint2str(mSeed));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Seeds this randomizer with a given seed (one thread of RandomizerMulti).
 *  \param inSeed Seed, nonzero (checked in Debug builds).
 *  \param ioSystem Evolutionary system (unused).
 *
 *  The generator is reseeded unless \c inSeed equals the seed it holds, as when its state
 *  was restored from a milestone: the restored state is then kept, as init() does.
 */
void Randomizer::initWithSeed(unsigned long inSeed, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inSeed != 0);
	if(inSeed != mSeed) seed(inSeed);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the seed and the state of the randomizer from its XML element.
 *  \param inIter XML element `<Randomizer>`.
 *  \param ioSystem Evolutionary system (unused).
 *  \throw Beagle::IOException If the element is not `<Randomizer>`, has no
 *    \c seed attribute, or has a nonzero seed and no state text.
 *  \throw Beagle::RunTimeException If the state text is invalid (setState()).
 *
 *  With a seed of 0, only the seed is read and the generator is unchanged.
 *  See the class description for the format.
 */
void Randomizer::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Randomizer"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Randomizer> expected!");

	string lSeedStr = inIter->getAttribute("seed");
	if(lSeedStr.empty())
		throw Beagle_IOExceptionNodeM(*inIter, "expected randomizer seed!");
	mSeed = str2uint(lSeedStr);

	if(mSeed != 0) {
		Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
		if((!lChild) || (lChild->getType() != Beagle::XML::eString))
			throw Beagle_IOExceptionNodeM(*inIter, "expected randomizer state!");
		setState(lChild->getValue());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers `ec.rand.seed`.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Without OpenMP, the key is a ULong, default 0, and this randomizer keeps
 *  its handle for init(). With OpenMP it is inserted as a one-value
 *  ULongArray, the type Beagle::RandomizerMulti uses, whichever of the two
 *  registers first; the randomizer then keeps no handle, and its init() must
 *  not be called.
 */
void Randomizer::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	std::ostringstream lStream;
	lStream << "Randomizer seed. A zero value means that ";
#ifdef BEAGLE_HAVE_DEV_URANDOM
	lStream << "the seed will be initialized using the /dev/urandom device.";
#else // BEAGLE_HAVE_DEV_URANDOM
	lStream << "the seed will be initialized using the current system time.";
#endif // BEAGLE_HAVE_DEV_URANDOM

#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	// Under OpenMP, ec.rand.seed is the ULongArray of RandomizerMulti, which seeds its
	// randomizers with initWithSeed(). The entry is inserted with that type whichever
	// component registers first, so that RandomizerMulti can always cast it; such a
	// Randomizer has no use for init().
	Register::Description lDescription(
		"Randomizer seed",
		"ULongArray",
		"0",
		lStream.str());
	Object::Handle lEntry = ioSystem.getRegister().insertEntry("ec.rand.seed", new ULongArray(1, 0), lDescription);
#else // BEAGLE_USE_OMP_R || BEAGLE_USE_OMP_NR
	Register::Description lDescription(
		"Randomizer seed",
		"ULong",
		"0",
		lStream.str());
	Object::Handle lEntry = ioSystem.getRegister().insertEntry("ec.rand.seed", new ULong(0), lDescription);
#endif // BEAGLE_USE_OMP_R || BEAGLE_USE_OMP_NR
	if(dynamic_cast<ULong*>(lEntry.getPointer()) != NULL) mRegisteredSeed = castHandleT<ULong>(lEntry);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the seed attribute and, unless the seed is 0, the state text.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented (unused).
 */
void Randomizer::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("seed", uint2str(mSeed));
	if(mSeed != 0) ioStreamer.insertStringContent(getState());
	Beagle_StackTraceEndM();
}
