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

/*!
 *  \file   Beagle/GP/BitBatchT.hpp
 *  \brief  Definition and implementation of the class template GP::BitBatchT.
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::BitBatchT, the bit-packed batch of Boolean values, its
 *  traits, and the reduction Beagle::GP::countEqual(). Since 4.1.0.
 */

#ifndef Beagle_GP_BitBatchT_hpp
#define Beagle_GP_BitBatchT_hpp

#include <bitset>
#include <cstdint>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/GP/BatchT.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class BitBatchT Beagle/GP/BitBatchT.hpp "Beagle/GP/BitBatchT.hpp"
 *  \brief Boolean values of a GP expression on 64 W fitness cases, packed 64 per
 *    word.
 *  \tparam W Number of 64-bit words (32 by default: 2048 cases, the 11-multiplexer).
 *  \ingroup GPF
 *  \ingroup BatchGP
 *
 *  The datum of Boolean batch evaluation (see the group BatchGP). Lane \e i is
 *  bit `i % 64` of word `i / 64`: lane 0 is the lowest bit of word 0. The
 *  Boolean primitives on it (Beagle::GP::LogicalBatchT, Beagle::GP::IfThenElseT)
 *  work on whole words, 64 cases per operation. The words are a plain array
 *  inside the object: a batch on the stack needs no allocation.
 *
 *  \par Initial values
 *  As for Beagle::GP::BatchT, the lanes are indeterminate when the object is
 *  default-initialized and false when it is value-initialized (`BitBatchT<>()`).
 *
 *  \par Padding
 *  When a data set does not fill its last chunk, Beagle::GP::BatchDataT repeats
 *  the last case in the remaining lanes; the operations compute them like the
 *  others (NOT flips them), and countEqual() skips them.
 *
 *  \par XML
 *  write() writes the lanes as a string of 0 and 1, lane 0 first, for the debug
 *  log. A batch is not read from XML.
 *
 *  \sa Beagle::GP::BatchT, Beagle::GP::LogicalBatchT, Beagle::GP::BatchDataT
 */
template <unsigned int W = 32>
class BitBatchT : public Object
{

	static_assert(W > 0, "A bit batch has at least one word");

public:

	//! GP::BitBatchT allocator type.
	typedef AllocatorT<BitBatchT<W>, Object::Alloc>
		Alloc;
	//! GP::BitBatchT handle type.
	typedef PointerT<BitBatchT<W>, Object::Handle>
		Handle;
	//! GP::BitBatchT bag type.
	typedef ContainerT<BitBatchT<W>, Object::Bag>
		Bag;

	//! Element type of the lanes.
	typedef bool Value;

	//! Number of 64-bit words.
	static constexpr unsigned int Words = W;

	//! Number of lanes (Boolean values).
	static constexpr unsigned int Width = 64 * W;

	//! Constructs a batch whose lanes are indeterminate, or false when value-initialized.
	BitBatchT() = default;

	/*!
	 *  \brief Constructs a batch with every lane set to a value.
	 *  \param inValue Value of every lane.
	 */
	explicit BitBatchT(bool inValue)
	{
		fill(inValue);
	}

	/*!
	 *  \brief Sets every lane to a value.
	 *  \param inValue Value of every lane.
	 */
	inline void fill(bool inValue)
	{
		const std::uint64_t lWord = inValue ? ~std::uint64_t(0) : std::uint64_t(0);
		for(unsigned int k = 0; k < W; ++k) mWords[k] = lWord;
	}

	/*!
	 *  \brief Returns a lane.
	 *  \param inLane Index of the lane, less than Width (checked in Debug builds only).
	 *  \return The value of the lane.
	 */
	inline bool get(unsigned int inLane) const
	{
		Beagle_AssertM(inLane < Width);
		return ((mWords[inLane / 64] >> (inLane % 64)) & std::uint64_t(1)) != 0;
	}

	/*!
	 *  \brief Sets a lane.
	 *  \param inLane Index of the lane, less than Width (checked in Debug builds only).
	 *  \param inValue New value of the lane.
	 */
	inline void set(unsigned int inLane, bool inValue)
	{
		Beagle_AssertM(inLane < Width);
		const std::uint64_t lBit = std::uint64_t(1) << (inLane % 64);
		if(inValue)
			mWords[inLane / 64] |= lBit;
		else
			mWords[inLane / 64] &= ~lBit;
	}

	/*!
	 *  \brief Returns a word of 64 lanes.
	 *  \param inWord Index of the word, less than W (checked in Debug builds only).
	 *  \return The word, which may be changed; lane `64 * inWord + b` is its bit \e b.
	 */
	inline std::uint64_t& word(unsigned int inWord)
	{
		Beagle_AssertM(inWord < W);
		return mWords[inWord];
	}

	/*!
	 *  \brief Returns a word of 64 lanes (const version).
	 *  \param inWord Index of the word, less than W (checked in Debug builds only).
	 *  \return The word.
	 */
	inline std::uint64_t word(unsigned int inWord) const
	{
		Beagle_AssertM(inWord < W);
		return mWords[inWord];
	}

	/*!
	 *  \brief Tests whether every lane equals the lane of another batch.
	 *  \param inRightObj Batch compared; must be a BitBatchT<W> (checked in Debug
	 *    builds, see castObjectT()).
	 *  \return True if the W words are equal, padding lanes included.
	 */
	virtual bool isEqual(const Object& inRightObj) const
	{
		Beagle_StackTraceBeginM();
		const BitBatchT& lRight = castObjectT<const BitBatchT&>(inRightObj);
		for(unsigned int k = 0; k < W; ++k) {
			if(mWords[k] != lRight.mWords[k]) return false;
		}
		return true;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Writes the lanes as a string of 0 and 1, lane 0 first.
	 *  \param ioStreamer Streamer whose open element receives the text.
	 *  \param inIndent Unused.
	 */
	virtual void write(Beagle::XML::Streamer& ioStreamer, [[maybe_unused]] bool inIndent = true) const
	{
		Beagle_StackTraceBeginM();
		std::string lText(Width, '0');
		for(unsigned int i = 0; i < Width; ++i) {
			if(get(i)) lText[i] = '1';
		}
		ioStreamer.insertStringContent(lText);
		Beagle_StackTraceEndM();
	}

private:

	std::uint64_t mWords[W];  //!< Lanes, 64 per word, lane 0 in the lowest bit of word 0.
};


/*!
 *  \brief Bit batch of 2048 Boolean values (32 words).
 *  \ingroup BatchGP
 */
typedef BitBatchT<32>
	BitBatch;


/*!
 *  \brief Traits of a Beagle::GP::BitBatchT: a batch of 64 W Boolean values.
 *  \tparam W Number of 64-bit words.
 *  \ingroup BatchGP
 */
template <unsigned int W>
struct BatchTraits<BitBatchT<W>>
{
	static constexpr bool         IsBatch = true;     //!< True: a batch.
	static constexpr bool         IsBitBatch = true;  //!< True: lanes packed 64 per word.
	static constexpr unsigned int Width = 64 * W;     //!< Number of lanes.
	typedef bool                  Value;              //!< Element type.
};


/*!
 *  \brief Number of lanes on which two bit batches agree, among the first ones.
 *  \tparam W Number of 64-bit words.
 *  \param inResult Values computed by a program.
 *  \param inTarget Expected values.
 *  \param inCount Number of lanes compared, the valid lanes of the chunk (at most
 *    64 W, checked in Debug builds only); the padding lanes after them are skipped.
 *  \return The number of lanes \e k < \p inCount where both batches hold the same
 *    value. Exact (a count), so a batch evaluation that uses it gives the same
 *    fitness as the scalar one.
 *  \ingroup BatchGP
 */
template <unsigned int W>
inline unsigned int countEqual(const BitBatchT<W>& inResult, const BitBatchT<W>& inTarget, unsigned int inCount)
{
	Beagle_AssertM(inCount <= BitBatchT<W>::Width);
	unsigned int       lCount = 0;
	const unsigned int lFull = inCount / 64;
	for(unsigned int k = 0; k < lFull; ++k)
		lCount += (unsigned int)std::bitset<64>(~(inResult.word(k) ^ inTarget.word(k))).count();
	const unsigned int lRest = inCount % 64;
	if(lRest != 0) {
		const std::uint64_t lMask = (std::uint64_t(1) << lRest) - 1;
		lCount += (unsigned int)std::bitset<64>(~(inResult.word(lFull) ^ inTarget.word(lFull)) & lMask).count();
	}
	return lCount;
}

}
}

#endif // Beagle_GP_BitBatchT_hpp
