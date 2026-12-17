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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/Randomizer.hpp
 *  \brief  Definition of the class Randomizer.
 *  \author Christian Gagne
 *  \author Marc Parizeau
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
 *  \class Randomizer Beagle/Randomizer.hpp "Beagle/Randomizer.hpp"
 *  \brief Random number generator class.
 *  \note The operator() allow compliance with the STL random number generator interface.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  The generator is the 32-bit Mersenne Twister, std::mt19937. Up to Open BEAGLE
 *  4.0.0-alpha2 it was PACC::Randomizer, built on the MTRand class of Richard J. Wagner
 *  (PACC 1.4.1, PACC/Util/MTRand.hpp, removed in 4.0, in git history);
 *  the line numbers cited in the comments of this class refer to it, as found in PACC
 *  1.4.1 and in the Open BEAGLE devel history up to commit 093f7d9. The conversions from 32-bit
 *  words to integers, floats and Gaussian numbers are ported from MTRand verbatim, so
 *  that a seed gives the same sequence of every method as before, and the state text
 *  (getState(), setState(), saved in milestones) keeps MTRand's format.
 *
 *  MTRand generates the Mersenne Twister words by blocks of 624: seeding computes the
 *  initial block and immediately the first output block, and its state text is that
 *  output block (untempered) followed by \c left, the number of its words not yet
 *  drawn (624 right after seeding, 0 after 624 draws). std::mt19937 instead keeps the
 *  last 624 words it generated, with no portable access to its position. This class
 *  therefore reproduces MTRand's representation by generating the next block: it
 *  keeps the 624 tempered outputs of MTRand's current block in mBlock, drawn from
 *  mEngine at once when MTRand would reload, and the count mLeft. The engine then
 *  always stands at the end of that block. getState() untempers mBlock; setState()
 *  tempers the words into mBlock and loads them into the engine as its last 624
 *  words (through a seed sequence, see Randomizer.cpp), from which it generates the
 *  following block exactly as MTRand's reload() would.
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
	virtual ~Randomizer()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual void initWithSeed(unsigned long inSeed, System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	//! Return a uniformly distributed random integer in range [0,\c inValue[.
	unsigned long operator()(unsigned long inValue)
	{
		return randInt(inValue - 1);
	}
	//! Return a uniformly distributed random boolean.
	bool getBoolean()
	{
		return randInt(1);
	}
	//! Return a uniformly distributed random integer in range [0,2^32[.
	unsigned long getInteger()
	{
		return randInt();
	}
	//! Return a uniformly distributed random integer in range [0,\c inValue].
	unsigned long getInteger(unsigned long inValue)
	{
		return randInt(inValue);
	}
	//! Return a uniformly distributed random integer in range [\c inLow,\c inHigh].
	long getInteger(long inLow, long inHigh)
	{
		return randInt(inHigh - inLow) + inLow;
	}
	//! Return a uniformly distributed random floating point number in range [0,1].
	double getFloat()
	{
		return rand();
	}
	//! Return a uniformly distributed random floating point number in range [0,\c inValue].
	double getFloat(const double& inValue)
	{
		return rand(inValue);
	}
	//! Return a uniformly distributed random floating point number in range [\c inLow,\c inHigh].
	double getFloat(const double& inLow, const double& inHigh)
	{
		return inLow + rand() * (inHigh - inLow);
	}
	//! Return a 53 bits uniformly distributed random floating point number in range [\c inLow,\c inHigh[. Default is [0,1[.
	double getFloat53(const double& inLow = 0, const double& inHigh = 1)
	{
		return inLow + rand53() * (inHigh - inLow);
	}
	//! Return a gaussian distributed random float with mean \c inMean and standard deviation \c inStdDev. Default is N(0,1).
	double getGaussian(const double& inMean = 0, const double& inStdDev = 1)
	{
		return randNorm(inMean, inStdDev);
	}

	std::string          getState() const;
	void                 setState(const std::string& inState);
	void                 seed(unsigned long inSeed);
	static unsigned long drawSeed();

	/*!
	 *  \brief Generate a floating-point number following a Gaussian distribution.
	 *  \param inMean Mean of the Gaussain distribution.
	 *  \param inStdDev Standard-error of the Gaussian distribution.
	 */
	inline double rollGaussian(double inMean = 0.0, double inStdDev = 1.0)
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(inStdDev >= 0.0);
		return randNorm(inMean, inStdDev);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Generate an positive integer following an uniform discrete distribution.
	 *  \param inLower Lower bound of the distribution.
	 *  \param inUpper Upper bound of the distribution.
	 *  \return Random positive integer generated in [inLower, inUpper].
	 */
	inline unsigned long rollInteger(unsigned long inLower = 0, unsigned long inUpper = ULONG_MAX)
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(inLower <= inUpper);
		return randInt(inUpper - inLower) + inLower;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Generate a number following a uniform distribution in the interval [inLower,inUpper).
	 *  \param inLower Lower bound of the uniform distribution.
	 *  \param inUpper Upper bound of the uniform distribution.
	 *  \return Random number generated in [inLower,inUpper).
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

	//! Real number in [0,1] (MTRand.hpp lines 164-165).
	double rand()
	{
		return double(randInt()) * (1.0 / 4294967295.0);
	}
	//! Real number in [0,n] (MTRand.hpp lines 167-168).
	double rand(const double& n)
	{
		return rand() * n;
	}
	//! Real number in [0,1) (MTRand.hpp lines 170-171).
	double randExc()
	{
		return double(randInt()) * (1.0 / 4294967296.0);
	}
	//! Real number in (0,1) (MTRand.hpp lines 176-177).
	double randDblExc()
	{
		return (double(randInt()) + 0.5) * (1.0 / 4294967296.0);
	}
	//! 53-bit real number in [0,1) (MTRand.hpp lines 182-186).
	double rand53()
	{
		unsigned long a = randInt() >> 5, b = randInt() >> 6;
		return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);  // by Isaku Wada
	}
	/*!
	 *  \brief Normal number by the Box-Muller method (MTRand.hpp lines 188-197).
	 *
	 *  As M. Parizeau noted in MTRand, the second argument is a standard deviation.
	 */
	double randNorm(const double& mean, const double& variance)
	{
		double r = std::sqrt(-2.0 * std::log(1.0 - randDblExc())) * variance;
		double phi = 2.0 * 3.14159265358979323846264338328 * randExc();
		return mean + r * std::cos(phi);
	}
	/*!
	 *  \brief Integer in [0,2^32-1] (MTRand.hpp lines 199-213).
	 *
	 *  MTRand returns the tempered word at index N-left of its block, then decrements
	 *  left; mBlock holds the words already tempered by std::mt19937.
	 */
	unsigned long randInt()
	{
		if(mLeft == 0) reload();
		return mBlock[N - mLeft--];
	}
	/*!
	 *  \brief Integer in [0,n] (MTRand.hpp lines 215-232).
	 *
	 *  Draws until a word masked to the bits used by \c n is at most \c n. The mask
	 *  covers at most 32 bits below the highest bit of \c n, as in MTRand: for
	 *  \c n >= 2^32 every draw is accepted, and the result is the 32-bit word masked
	 *  (so values above 2^32-1 never occur).
	 */
	unsigned long randInt(const unsigned long& n)
	{
		unsigned long used = n;
		used |= used >> 1;
		used |= used >> 2;
		used |= used >> 4;
		used |= used >> 8;
		used |= used >> 16;
		unsigned long i;
		do
			i = randInt() & used;  // toss unused bits to shorten search
		while(i > n);
		return i;
	}

	void                 reload();
	static unsigned long hash(std::time_t t, std::clock_t c);

	std::mt19937  mEngine;       //!< Mersenne Twister engine, at the end of MTRand's current block.
	std::uint32_t mBlock[N];     //!< Tempered words of MTRand's current block.
	unsigned long mLeft;         //!< Words of the block not yet drawn (MTRand's left).

	ULong::Handle mRegisteredSeed;  //!< Registered seed of the random number generator (OMP NONE).
	unsigned long mSeed;            //!< Seed used to initialize the random number generator.
};


/*!
 *  \brief Return the seed of OpenMP thread \c inThread derived from the master seed \c inMaster.
 *  \param inMaster Master seed, the value of ec.rand.seed.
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
 *  \brief Shuffle the range [inFirst,inLast) with the randomizer \c ioRand.
 *  \param inFirst Beginning of the range.
 *  \param inLast End of the range.
 *  \param ioRand Randomizer, called as ioRand(k) for a draw in [0,k).
 *
 *  Replacement for std::random_shuffle (removed in C++17), with the libstdc++
 *  algorithm and so the same draws and permutation as PACC::randomShuffle.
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
