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
 *  \file   Beagle/Core/Randomizer.hpp
 *  \brief  Definition of the class Randomizer.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Randomizer, the random number generator of a system, and
 *  two helpers: Beagle::deriveThreadSeed(), which gives each OpenMP thread its
 *  seed, and Beagle::randomShuffle(), which shuffles a range with a Randomizer.
 */

#ifndef Beagle_Core_Randomizer_hpp
#define Beagle_Core_Randomizer_hpp

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <random>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ULong.hpp"

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif //BEAGLE_HAVE_OPENMP

namespace Beagle
{

// Forward declaration
class System;

/*!
 *  \class Randomizer Beagle/Core/Randomizer.hpp "Beagle/Core/Randomizer.hpp"
 *  \brief Random number generator of a system: a 32-bit Mersenne Twister with the draws of MTRand.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  Every random decision of an evolution (initialization, selection, crossover
 *  and mutation points, shuffles) draws from the system's randomizer, obtained
 *  with Beagle::System::getRandomizer() or Context::getSystem().getRandomizer().
 *  Without OpenMP the system has one Randomizer, the component named
 *  "Randomizer". With OpenMP (BEAGLE_OMP_MODE STATIC or DYNAMIC) it has a
 *  Beagle::RandomizerMulti that holds one Randomizer per thread, and
 *  getRandomizer() returns the calling thread's.
 *
 *  \par Draws
 *  All the methods are built on one draw of a 32-bit word, \f$w \in [0, 2^{32}-1]\f$:
 *  | Method | Result | Words drawn |
 *  |---|---|---|
 *  | getInteger() | \f$w\f$, in \f$[0, 2^{32}-1]\f$ | 1 |
 *  | getInteger(n), operator()(n+1) | integer in \f$[0, n]\f$, uniform | 1 or more (rejection) |
 *  | getInteger(lo, hi), rollInteger(lo, hi) | integer in \f$[lo, hi]\f$, uniform | 1 or more (2 per try if \f$hi - lo \ge 2^{32}\f$) |
 *  | getBoolean() | 0 or 1 | 1 |
 *  | getFloat() | \f$w / (2^{32}-1)\f$, in \f$[0, 1]\f$ | 1 |
 *  | getFloat(x), getFloat(lo, hi) | in \f$[0, x]\f$, \f$[lo, hi]\f$ | 1 |
 *  | rollUniform(lo, hi) | \f$lo + (hi - lo)\, w / 2^{32}\f$, in \f$[lo, hi)\f$ | 1 |
 *  | getFloat53(lo, hi) | in \f$[lo, hi)\f$ with 53 random bits | 2 |
 *  | getGaussian(m, s), rollGaussian(m, s) | normal with mean \f$m\f$ and standard deviation \f$s\f$ | 2, then 0 (pairs) |
 *  Bounded integers use rejection: with the mask \f$2^k - 1\f$, the smallest such
 *  number not below \f$n\f$, a word is masked and redrawn while it exceeds
 *  \f$n\f$, so that every value of \f$[0, n]\f$ is equally likely (fewer than two
 *  draws on average). For \f$n \ge 2^{32}\f$, each try joins two words (the
 *  first one gives the high 32 bits). Normal numbers use the Box-Muller
 *  method, which turns two words into two independent standard normal values:
 *  with \f$u_1 \in (0, 1)\f$ and \f$u_2 \in [0, 1)\f$ drawn from the two words and
 *  \f$\rho = \sqrt{-2 \ln(1 - u_1)}\f$, they are \f$z_1 = \rho \cos(2 \pi u_2)\f$ and
 *  \f$z_2 = \rho \sin(2 \pi u_2)\f$. Since 4.1.0, both are used: a normal draw that
 *  finds no value kept draws the two words, returns \f$m + s z_1\f$ and keeps
 *  \f$z_2\f$; the next normal draw (whatever its \f$m\f$ and \f$s\f$) returns
 *  \f$m + s z_2\f$ and draws no word. The other methods neither use nor change
 *  the kept value. Up to 4.0.0, \f$z_2\f$ was discarded and every normal draw took
 *  two words: the first normal draw after seeding gives the value 4.0.0 gave, but
 *  from the second normal draw on, the sequence differs (half as many words are drawn,
 *  which also shifts the draws of the other methods that follow).
 *
 *  \par Generator and compatibility with earlier versions
 *  The generator is the 32-bit Mersenne Twister (MT19937), whose words are those
 *  of std::mt19937 for the same seed. Up to Open BEAGLE
 *  4.0.0-alpha2 it was PACC::Randomizer, built on the MTRand class of Richard J. Wagner
 *  (PACC 1.4.1, PACC/Util/MTRand.hpp, removed in 4.0, in git history);
 *  the line numbers cited in the comments of this class refer to it, as found in PACC
 *  1.4.1 and in the Open BEAGLE devel history up to commit 093f7d9. The conversions from 32-bit
 *  words to integers, floats and Gaussian numbers are ported from MTRand verbatim, so
 *  that a seed gives the same sequence of every method as before (normal draws up to
 *  4.0.0 only: since 4.1.0 they keep the second value of each pair, see above), and
 *  the state text (getState(), setState(), saved in milestones) keeps MTRand's format,
 *  with one optional field added in 4.1.0 for the kept normal value.
 *
 *  MTRand generates the Mersenne Twister words by blocks of 624: seeding computes the
 *  initial block and immediately the first output block, and its state text is that
 *  output block (untempered) followed by \c left, the number of its words not yet
 *  drawn (624 right after seeding, 0 after 624 draws). This class keeps the same
 *  representation: mState holds the 624 untempered words of the current block
 *  (MTRand's state array), mBlock the same words tempered, ready to be drawn, and
 *  mLeft the count. When the block is used up, reload() computes the next one in
 *  place from mState with the MT19937 recurrence (MTRand's three twist loops) and
 *  tempers it into mBlock:
 *  \verbatim
    mBlock:  | w[0] w[1] ... w[624-mLeft-1] | w[624-mLeft] ... w[623] |
               already drawn                  next draws, in order
    mState:  the same 624 words, untempered; reload() twists them into the next block
    \endverbatim
 *  The words are exactly those of std::mt19937 seeded with the same value (the
 *  unit tests compare several blocks). Up to 4.0.0 this class drew each block from
 *  a std::mt19937 engine; generating the block in one pass avoids the engine's
 *  per-word bookkeeping and is faster with libc++ (Apple clang), whose engine
 *  twists one word at each call. setState() keeps one rule of the standard engine,
 *  which 4.0.0 loaded the words into: a state text whose words are all 0, but
 *  for the low 31 bits of the first word (which the recurrence never reads),
 *  would make every following word 0, and the standard's seed(q) then sets the
 *  first word to \f$2^{31}\f$. setState() sets the top bit of mState[0] in that
 *  case, so that such a text continues as it did in 4.0.0, and getState() writes
 *  the words of mBlock untempered, that is as read. No seed reaches that state.
 *
 *  \par Register parameters
 *  Without OpenMP:
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.rand.seed` | ULong | 0 | Seed; 0 draws one (see init()) and writes it back. Only its low 32 bits seed the generator. |
 *  With OpenMP, `ec.rand.seed` is a ULongArray owned by Beagle::RandomizerMulti,
 *  which seeds each thread's Randomizer with initWithSeed(); a Randomizer that
 *  registers first inserts it with that type.
 *
 *  \par XML
 *  The element holds the seed and, unless the seed is 0, the state: the 624
 *  untempered words of the current block and the count of words not yet drawn,
 *  separated by commas (625 numbers, shown symbolically here):
 *  \code{.xml}
 *  <Randomizer seed="5">w0,w1,...,w623,left</Randomizer>
 *  \endcode
 *  When a normal value is kept (an odd number of normal draws since the last
 *  pair started, see Draws), it follows as a 626th field, the standard normal
 *  \f$z_2\f$ written in decimal with 17 significant digits, which read back as
 *  the same double (here, seed 5 after one normal draw):
 *  \code{.xml}
 *  <Randomizer seed="5">w0,w1,...,w623,622,0.24076632664248521</Randomizer>
 *  \endcode
 *  A text of 625 fields (written by 4.0.0, or with no value kept) loads with no
 *  value kept, so that the next normal draw starts a new pair. Open BEAGLE 4.0.0
 *  reads a 626-field text too: it ignores the last field (and so does not
 *  continue the sequence exactly).
 *  Reading it (from a milestone given to `-OBrestart`) restores the seed and
 *  the state; init() then keeps the state, so that the run continues the
 *  sequence it had reached.
 *
 *  \par Threading and life cycle
 *  A Randomizer is not thread-safe: each thread must draw from its own (which
 *  System::getRandomizer() provides). In a system without OpenMP: the
 *  constructor seeds the generator, registerParams() registers
 *  `ec.rand.seed`, a milestone read may restore the seed and the state, and
 *  init(), called by Beagle::System::initComponents() before the other
 *  components are initialized, seeds the generator from the register value
 *  unless the state was restored with that same seed.
 *
 *  \sa Beagle::RandomizerMulti, Beagle::QuasiRandom, Beagle::deriveThreadSeed, Beagle::randomShuffle
 */
class Randomizer : public Component
{

public:

	//! Randomizer allocator type.
	typedef AllocatorT<Randomizer, Component::Alloc>
		Alloc;
	//! Randomizer handle type.
	typedef PointerT<Randomizer, Component::Handle>
		Handle;
	//! Randomizer bag type.
	typedef ContainerT<Randomizer, Component::Bag>
		Bag;

	Randomizer(unsigned long inSeed = 0);
	//! Destructor.
	virtual ~Randomizer()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual void initWithSeed(unsigned long inSeed, System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Draws an integer uniformly in [0, \p inValue - 1]; the interface std::random_shuffle expected.
	 *  \param inValue Number of possible values; must be at least 1 (0 wraps
	 *    around and gives a value uniform in [0, ULONG_MAX]).
	 *  \return The integer drawn.
	 */
	unsigned long operator()(unsigned long inValue)
	{
		return randInt(inValue - 1);
	}
	/*!
	 *  \brief Draws a boolean, true or false with probability 1/2.
	 *  \return The value drawn (the lowest bit of one word).
	 */
	bool getBoolean()
	{
		return randInt(1);
	}
	/*!
	 *  \brief Draws a 32-bit word.
	 *  \return An integer uniform in [0, 2^32 - 1].
	 */
	unsigned long getInteger()
	{
		return randInt();
	}
	/*!
	 *  \brief Draws an integer uniformly in [0, \p inValue].
	 *  \param inValue Largest value.
	 *  \return The integer drawn.
	 */
	unsigned long getInteger(unsigned long inValue)
	{
		return randInt(inValue);
	}
	/*!
	 *  \brief Draws an integer uniformly in [\p inLow, \p inHigh].
	 *  \param inLow Smallest value.
	 *  \param inHigh Largest value; must not be below \p inLow (not checked).
	 *  \return The integer drawn.
	 */
	long getInteger(long inLow, long inHigh)
	{
		return randInt(inHigh - inLow) + inLow;
	}
	/*!
	 *  \brief Draws a real number in [0, 1], both ends included.
	 *  \return One word divided by 2^32 - 1.
	 */
	double getFloat()
	{
		return rand();
	}
	/*!
	 *  \brief Draws a real number in [0, \p inValue], both ends included.
	 *  \param inValue Upper end.
	 *  \return getFloat() times \p inValue.
	 */
	double getFloat(const double& inValue)
	{
		return rand(inValue);
	}
	/*!
	 *  \brief Draws a real number in [\p inLow, \p inHigh], both ends included.
	 *  \param inLow Lower end.
	 *  \param inHigh Upper end.
	 *  \return \p inLow + getFloat() (\p inHigh - \p inLow).
	 */
	double getFloat(const double& inLow, const double& inHigh)
	{
		return inLow + rand() * (inHigh - inLow);
	}
	/*!
	 *  \brief Draws a real number in [\p inLow, \p inHigh) with full double precision.
	 *  \param inLow Lower end, included.
	 *  \param inHigh Upper end, excluded.
	 *  \return \p inLow + \f$u\f$ (\p inHigh - \p inLow), where \f$u \in [0, 1)\f$ is
	 *    made of 53 random bits from two words (27 and 26 bits).
	 */
	double getFloat53(const double& inLow = 0, const double& inHigh = 1)
	{
		return inLow + rand53() * (inHigh - inLow);
	}
	/*!
	 *  \brief Draws a normal number (Box-Muller pairs: two words for the first
	 *    value of a pair, none for the second; see the class description).
	 *  \param inMean Mean.
	 *  \param inStdDev Standard deviation (not the variance).
	 *  \return The number drawn.
	 */
	double getGaussian(const double& inMean = 0, const double& inStdDev = 1)
	{
		return randNorm(inMean, inStdDev);
	}

	std::string          getState() const;
	void                 setState(const std::string& inState);
	void                 seed(unsigned long inSeed);
	static unsigned long drawSeed();

	/*!
	 *  \brief Draws a normal number (Box-Muller pairs: two words for the first
	 *    value of a pair, none for the second; see the class description).
	 *  \param inMean Mean.
	 *  \param inStdDev Standard deviation (not the variance); must not be negative,
	 *    checked in Debug builds.
	 *  \return The number drawn; the same draws as getGaussian().
	 */
	inline double rollGaussian(double inMean = 0.0, double inStdDev = 1.0)
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(inStdDev >= 0.0);
		return randNorm(inMean, inStdDev);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Draws an integer uniformly in [\p inLower, \p inUpper].
	 *  \param inLower Smallest value.
	 *  \param inUpper Largest value; must not be below \p inLower, checked in
	 *    Debug builds.
	 *  \return The integer drawn.
	 *
	 *  A span \p inUpper - \p inLower below 2^32 uses one word per try, as
	 *  MTRand did; a wider span uses two words per try (see the protected
	 *  randInt(const unsigned long&)). With the default bounds the result is
	 *  uniform in [0, ULONG_MAX].
	 */
	inline unsigned long rollInteger(unsigned long inLower = 0, unsigned long inUpper = ULONG_MAX)
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(inLower <= inUpper);
		return randInt(inUpper - inLower) + inLower;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Draws a real number in [\p inLower, \p inUpper).
	 *  \param inLower Lower end, included.
	 *  \param inUpper Upper end, excluded; must not be below \p inLower, checked in
	 *    Debug builds.
	 *  \return \p inLower + (\p inUpper - \p inLower) \f$w / 2^{32}\f$ for one word \f$w\f$.
	 */
	inline double rollUniform(double inLower = 0.0, double inUpper = 1.0)
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(inLower <= inUpper);
		return (randExc() * (inUpper - inLower)) + inLower;
		Beagle_StackTraceEndM();
	}

protected:

	//! Number of words in a Mersenne Twister block (MTRand::N).
	enum
	{
		N = 624
	};

	// Conversions ported verbatim from MTRand (PACC/Util/MTRand.hpp, removed in 4.0,
	// line numbers given for each). MTRand's uint32 is unsigned long.

	/*!
	 *  \brief Real number in [0,1] (MTRand.hpp lines 164-165).
	 *  \return One word divided by 2^32 - 1.
	 */
	double rand()
	{
		return double(randInt()) * (1.0 / 4294967295.0);
	}
	/*!
	 *  \brief Real number in [0,n] (MTRand.hpp lines 167-168).
	 *  \param n Upper end.
	 *  \return rand() times \p n.
	 */
	double rand(const double& n)
	{
		return rand() * n;
	}
	/*!
	 *  \brief Real number in [0,1) (MTRand.hpp lines 170-171).
	 *  \return One word divided by 2^32.
	 */
	double randExc()
	{
		return double(randInt()) * (1.0 / 4294967296.0);
	}
	/*!
	 *  \brief Real number in (0,1) (MTRand.hpp lines 176-177).
	 *  \return One word plus 1/2, divided by 2^32.
	 */
	double randDblExc()
	{
		return (double(randInt()) + 0.5) * (1.0 / 4294967296.0);
	}
	/*!
	 *  \brief 53-bit real number in [0,1) (MTRand.hpp lines 182-186).
	 *  \return \f$(a\, 2^{26} + b) / 2^{53}\f$, with \f$a\f$ the top 27 bits of one word
	 *    and \f$b\f$ the top 26 bits of the next.
	 */
	double rand53()
	{
		unsigned long a = randInt() >> 5, b = randInt() >> 6;
		return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);  // by Isaku Wada
	}
	/*!
	 *  \brief Normal number by the Box-Muller method (MTRand.hpp lines 188-197), using both values of each pair.
	 *  \param mean Mean.
	 *  \param variance Standard deviation, despite its name: as M. Parizeau noted in
	 *    MTRand, the value multiplies the normal deviate.
	 *  \return If a value is kept (mHasGaussian), \p mean + \p variance mGaussian,
	 *    and no word is drawn. Otherwise \p mean + \p variance \f$\sqrt{-2 \ln(1 - u_1)} \cos(2 \pi u_2)\f$,
	 *    with \f$u_1\f$ from randDblExc() and \f$u_2\f$ from randExc(), computed as
	 *    MTRand did (the same value as 4.0.0), and
	 *    \f$\sqrt{-2 \ln(1 - u_1)} \sin(2 \pi u_2)\f$ is kept for the next call.
	 */
	double randNorm(const double& mean, const double& variance)
	{
		if(mHasGaussian) {
			mHasGaussian = false;
			return mean + variance * mGaussian;
		}
		const double lRadius = std::sqrt(-2.0 * std::log(1.0 - randDblExc()));
		const double phi = 2.0 * 3.14159265358979323846264338328 * randExc();
		const double r = lRadius * variance;
		mGaussian = lRadius * std::sin(phi);
		mHasGaussian = true;
		return mean + r * std::cos(phi);
	}
	/*!
	 *  \brief Integer in [0,2^32-1] (MTRand.hpp lines 199-213).
	 *  \return The next word of the block; a new block is drawn first when all
	 *    624 have been used.
	 *
	 *  MTRand returns the tempered word at index N-left of its block, then decrements
	 *  left; mBlock holds the words already tempered by reload().
	 */
	unsigned long randInt()
	{
		if(mLeft == 0) reload();
		return mBlock[N - mLeft--];
	}
	/*!
	 *  \brief Integer in [0,n] (MTRand.hpp lines 215-232).
	 *  \param n Largest value.
	 *  \return The integer drawn.
	 *
	 *  Draws until a word masked to the bits used by \c n is at most \c n. The mask
	 *  is \c n with every bit below its highest set bit also set (shifts by 1, 2,
	 *  4, 8 and 16, as in MTRand, and 32), that is \f$2^k - 1\f$. For \c n < 2^32
	 *  a try draws one word, as in MTRand. For \c n >= 2^32 (which MTRand did
	 *  not support: it masked one 32-bit word and never exceeded 2^32 - 1) a try
	 *  joins two words, the first one giving the high 32 bits.
	 */
	unsigned long randInt(const unsigned long& n)
	{
		unsigned long used = n;
		used |= used >> 1;
		used |= used >> 2;
		used |= used >> 4;
		used |= used >> 8;
		used |= used >> 16;
		used |= (used >> 16) >> 16;  // two shifts: a 32-bit unsigned long has nothing to shift
		unsigned long i;
		if(n <= 0xFFFFFFFFUL) {
			do
				i = randInt() & used;  // toss unused bits to shorten search
			while(i > n);
		} else {
			do {
				const unsigned long lHigh = randInt();
				i = (((lHigh << 16) << 16) | randInt()) & used;
			} while(i > n);
		}
		return i;
	}

	void                 reload();
	static unsigned long hash(std::time_t t, std::clock_t c);

	std::uint32_t mState[N];     //!< Untempered words of MTRand's current block (MTRand's state array), from which reload() twists the next block.
	std::uint32_t mBlock[N];     //!< Tempered words of MTRand's current block.
	unsigned long mLeft;         //!< Words of the block not yet drawn (MTRand's left).
	double        mGaussian;     //!< Second standard normal value of the last Box-Muller pair, valid when mHasGaussian is true.
	bool          mHasGaussian;  //!< Whether mGaussian holds a value not yet returned by randNorm().

	ULong::Handle mRegisteredSeed;  //!< Value of `ec.rand.seed`; NULL under OpenMP, where the key is a ULongArray.
	unsigned long mSeed;            //!< Seed the generator was last seeded with or read with; written in milestones.
};


/*!
 *  \brief Returns the seed of OpenMP thread \p inThread, derived from the master seed \p inMaster.
 *  \param inMaster Master seed, the single value of `ec.rand.seed`.
 *  \param inThread Thread number.
 *  \return \c inMaster for thread 0, so that a one-thread run uses the seed as given;
 *    otherwise a nonzero 32-bit seed.
 *
 *  Thread \c inThread > 0 gets the SplitMix64 output for the state
 *  \c inMaster + \c inThread times the golden gamma 0x9E3779B97F4A7C15, cut to its low
 *  32 bits (the Randomizer uses 32 bits of a seed). A zero result, which would mean
 *  "draw a seed" to the Randomizer, is skipped: the index \c inThread is replaced by
 *  \c inThread + (attempt << 32), attempt = 1, 2, ..., until the low 32 bits are not
 *  all zero. These indices are never a thread number, so the retry cannot give the
 *  seed of another thread.
 */
inline unsigned long deriveThreadSeed(unsigned long inMaster, unsigned int inThread)
{
	if(inThread == 0) return inMaster;
	const std::uint64_t lGamma = 0x9E3779B97F4A7C15ULL;
	for(std::uint64_t lAttempt = 0;; ++lAttempt) {
		const std::uint64_t lIndex = std::uint64_t(inThread) + (lAttempt << 32);
		std::uint64_t       lZ = std::uint64_t(inMaster) + lIndex * lGamma;
		lZ = (lZ ^ (lZ >> 30)) * 0xBF58476D1CE4E5B9ULL;
		lZ = (lZ ^ (lZ >> 27)) * 0x94D049BB133111EBULL;
		lZ ^= (lZ >> 31);
		const std::uint32_t lSeed = static_cast<std::uint32_t>(lZ);
		if(lSeed != 0) return lSeed;
	}
}


/*!
 *  \brief Shuffles the range [\p inFirst, \p inLast) with a randomizer.
 *  \tparam RandomIt Random-access iterator type.
 *  \param inFirst Beginning of the range.
 *  \param inLast End of the range.
 *  \param ioRand Randomizer, called as ioRand(k) for a draw in [0, k).
 *
 *  Replacement for std::random_shuffle (removed in C++17), with the libstdc++
 *  algorithm and so the same draws and permutation as PACC::randomShuffle: for
 *  \f$i = 1, \ldots, n-1\f$, element \f$i\f$ is swapped with element \f$j\f$, \f$j\f$
 *  drawn in \f$[0, i]\f$ (a Fisher-Yates shuffle, \f$n - 1\f$ draws). An empty
 *  range draws nothing.
 */
template <class RandomIt>
void randomShuffle(RandomIt inFirst, RandomIt inLast, Randomizer& ioRand)
{
	if(inFirst == inLast) return;
	for(RandomIt lIt = inFirst + 1; lIt != inLast; ++lIt)
		std::iter_swap(lIt, inFirst + ioRand((lIt - inFirst) + 1));
}

}

#endif // Beagle_Core_Randomizer_hpp
