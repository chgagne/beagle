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
 *  \file   Beagle/BitStr/BitString.hpp
 *  \brief  Definition of the type BitStr::BitString.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BitStr::BitString, the bit string genotype, and its
 *  Beagle::BitStr::BitString::DecodingKey, which maps groups of bits to real numbers.
 */


#ifndef Beagle_BitStr_BitString_hpp
#define Beagle_BitStr_BitString_hpp

#include <vector>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace BitStr
{

/*!
 *  \class BitString Beagle/BitStr/BitString.hpp "Beagle/BitStr/BitString.hpp"
 *  \brief Bit string genotype: a `std::vector<bool>`, optionally decoded into real numbers.
 *  \ingroup BitStrF
 *  \ingroup Pop
 *
 *  BitString is the genotype of the classic genetic algorithm. It is a
 *  Beagle::Genotype and a `std::vector<bool>` at once: operators and evaluation
 *  code read and write the bits with the vector interface (`size()`,
 *  `operator[]`, `resize()`). An individual made by the library's
 *  initialization operators holds exactly one bit string; the crossover and
 *  mutation operators accept individuals with several. The length is fixed by
 *  the initialization (`bitstr.init.numberbits`); no operator of the library
 *  changes it.
 *
 *  \par Decoding into real numbers
 *  A bit string can encode a vector of real numbers, each on a fixed number of
 *  bits. A Beagle::BitStr::BitString::DecodingKey gives, for one number, its
 *  interval \f$[a, b]\f$ and its number of bits \e m; a vector of keys
 *  describes the whole string, key \e j taking the \e m_j bits that follow those
 *  of key \e j - 1. decode() reads each group as an unsigned binary integer
 *  \e g, most significant bit first, and maps it linearly onto the interval:
 *  \f[ x = a + \frac{g}{2^m - 1}\,(b - a), \f]
 *  so that the all-zeros group gives \e a, the all-ones group gives \e b, and
 *  the resolution is \f$(b - a)/(2^m - 1)\f$. decodeGray() first converts each
 *  group from reflected Gray code to binary (the first bit is kept, each next
 *  binary bit is the exclusive or of the Gray bit and the previous binary bit),
 *  then decodes it the same way. With Gray code, consecutive integers differ by
 *  one bit, so a single bit flip can move the value by one step. For example,
 *  with two keys of 3 bits on [0, 7] and [-1, 1]:
 *  \verbatim
    bits        1 0 1 | 0 1 1
    decode()    g = 5 -> x = 5      g = 3 -> x = -1 + 3/7 * 2 = -0.142857...
    decodeGray  binary 1 1 0 -> 6   binary 0 1 0 -> 2 -> x = -1 + 2/7 * 2 = -0.428571...
    \endverbatim
 *  The keys must cover the string exactly (the sum of the \e m_j is the
 *  length), each \e m must be in [1, 63] (the group is read into an
 *  `unsigned long long`) and each \e a must be smaller than its \e b. These
 *  conditions throw a Beagle::RunTimeException (in every build since 4.0;
 *  before, only Debug builds checked them, and Release builds read a string
 *  shorter than the keys past its end). The maxfct example decodes five
 *  numbers of 25 bits on [-200, 200] with decodeGray().
 *
 *  \par Comparisons
 *  isEqual() is true for strings of the same length with the same bits.
 *  isLess() compares the bits lexicographically (0 before 1) over the length
 *  of the shorter string only, so a string and its extension are neither less
 *  than nor greater than each other.
 *
 *  \par XML
 *  The genotype is written as a `Genotype` element (see Beagle::Genotype) with
 *  the bits as its text, first bit first, and a `size` attribute:
 *  \code{.xml}
 *  <Genotype type="BitStr-BitString" size="8">01101001</Genotype>
 *  \endcode
 *  On reading, `type` is optional (if present it must be `BitStr-BitString`)
 *  and `size` is ignored: the length is the number of digits read. Whitespace
 *  between the digits is skipped, any other character than 0 or 1 is an error,
 *  and an empty element gives an empty string. The `type` attribute, if
 *  present, must be `BitStr-BitString` or the name written up to 4.0.0-alpha2,
 *  `GA-BitString` (a legacy alias in the factory as well); writing always uses
 *  `BitStr-BitString`.
 *
 *  \sa Beagle::BitStr::Package, Beagle::BitStr::InitUniformOp,
 *      Beagle::BitStr::MutationFlipBitOp
 */
class BitString : public Genotype, public std::vector<bool>
{

public:

	/*!
	 *  \struct DecodingKey Beagle/BitStr/BitString.hpp "Beagle/BitStr/BitString.hpp"
	 *  \brief Encoding of one real number in a bit string: its interval and its number of bits.
	 *
	 *  A vector of keys (DecodingKeyVector) describes a whole string, one key per
	 *  number, in the order of the bits; see the class description of
	 *  Beagle::BitStr::BitString for the decoding.
	 */
	struct DecodingKey
	{
		double       mLowerBound;    //!< Value decoded from a group of zeros.
		double       mUpperBound;    //!< Value decoded from a group of ones.
		unsigned int mEncoding;      //!< Number of bits of the group.

		/*!
		 *  \brief Constructs a decoding key.
		 *  \param inLowerBound Value decoded from a group of zeros; must be smaller
		 *    than \p inUpperBound.
		 *  \param inUpperBound Value decoded from a group of ones.
		 *  \param inEncoding Number of bits of the group, in [1, 63].
		 */
		DecodingKey(double       inLowerBound = 0.0,
		            double       inUpperBound = 1.0,
		            unsigned int inEncoding = 1) :
			mLowerBound(inLowerBound),
			mUpperBound(inUpperBound),
			mEncoding(inEncoding)
		{ }
	};

	//! Decoding keys of a whole string, one per encoded number, in the order of the bits.
	typedef std::vector<BitString::DecodingKey> DecodingKeyVector;

	//! BitString allocator type.
	typedef AllocatorT<BitString, Genotype::Alloc> Alloc;
	//! BitString handle type.
	typedef PointerT<BitString, Genotype::Handle> Handle;
	//! BitString bag type.
	typedef ContainerT<BitString, Genotype::Bag> Bag;

	explicit BitString(unsigned int inSize = 0, bool inModel = false);

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	void                       decode(const BitString::DecodingKeyVector& inKeys, std::vector<double>& outVector) const;
	void                       decodeGray(const BitString::DecodingKeyVector& inKeys, std::vector<double>& outVector) const;
	virtual unsigned int       getSize() const;
	virtual const std::string& getType() const;
	virtual void               swap(unsigned int inI, unsigned int inJ);
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual bool               isLess(const Object& inRightObj) const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	static void convertBin2Dec(const BitString::DecodingKeyVector& inKeys,
	                           const std::vector<bool>&            inBitString,
	                           std::vector<double>&                outVector);
	static void convertGray2Bin(const BitString::DecodingKeyVector& inKeys,
	                            const std::vector<bool>&            inGrayBitString,
	                            std::vector<bool>&                  outBinBitString);

private:

	static void checkDecodingKeys(const BitString::DecodingKeyVector& inKeys);
};

}
}

#endif // Beagle_BitStr_BitString_hpp
