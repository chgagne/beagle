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
 *  \file   Beagle/BitStr/BitString.cpp
 *  \brief  Source code of class BitStr::BitString.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */


#include "Beagle/BitStr.hpp"

#include <algorithm>


using namespace Beagle;


/*!
 *  \brief Constructs a bit string of \p inSize bits, all equal to \p inModel.
 *  \param inSize Number of bits.
 *  \param inModel Value of every bit.
 */
BitStr::BitString::BitString(unsigned int inSize, bool inModel) :
	std::vector<bool>(inSize, inModel)
{ }


namespace
{

#ifdef BEAGLE_HAVE_LONG_LONG
//! Unsigned integer type into which a group of bits is read.
typedef unsigned long long EncodingType;
#else // BEAGLE_HAVE_LONG_LONG
//! Unsigned integer type into which a group of bits is read.
typedef unsigned long EncodingType;
#endif // BEAGLE_HAVE_LONG_LONG

/*!
 *  \brief Decodes checked keys in one pass over the bits, binary or Gray coded.
 *  \tparam Gray True if each group is Gray coded, false if it is binary coded.
 *  \param inKeys Decoding keys, already checked (bounds and numbers of bits).
 *  \param inBitString Bits to decode; must hold the keys' total number of bits.
 *  \param outVector Resized to the number of keys and filled with the decoded values.
 *
 *  Gives the same values, bit for bit, as BitString::convertGray2Bin() (for
 *  Gray code) followed by BitString::convertBin2Dec(), without the temporary
 *  binary string: within a group, the binary bit is the Gray bit exclusive-or
 *  the previous binary bit, which is reset at the start of each group. The
 *  integer of the group and the floating-point formula are those of
 *  convertBin2Dec().
 */
template <bool Gray>
void decodeChecked(const BitStr::BitString::DecodingKeyVector& inKeys,
                   const std::vector<bool>&                    inBitString,
                   std::vector<double>&                        outVector)
{
	outVector.resize(inKeys.size());
	std::vector<bool>::const_iterator lBit = inBitString.begin();
	for(unsigned int j = 0; j < inKeys.size(); j++) {
		EncodingType lGene = 0;
		EncodingType lPrevious = 0;
		for(unsigned int k = 0; k < inKeys[j].mEncoding; ++k) {
			EncodingType lValue = ((*lBit++) ? 1 : 0);
			if(Gray) {
				lValue ^= lPrevious;
				lPrevious = lValue;
			}
			lGene <<= 1;
			lGene |= lValue;
		}
		EncodingType lDiv = ~0;
		lDiv <<= inKeys[j].mEncoding;
		lDiv = ~lDiv;
		double lTempVal = double(lGene) / double(lDiv);
		outVector[j] =
			inKeys[j].mLowerBound + (lTempVal * (inKeys[j].mUpperBound - inKeys[j].mLowerBound));
	}
}

} // namespace


/*!
 *  \brief Checks that each key has a lower bound smaller than its upper bound
 *    and a number of bits in [1, 63].
 *  \param inKeys Decoding keys to check.
 *  \throw Beagle::RunTimeException For the first invalid key, with the message
 *    of convertBin2Dec() (which made these checks up to 4.0.0).
 */
void BitStr::BitString::checkDecodingKeys(const BitStr::BitString::DecodingKeyVector& inKeys)
{
	Beagle_StackTraceBeginM();
	for(unsigned int i = 0; i < inKeys.size(); i++) {
		if(inKeys[i].mLowerBound >= inKeys[i].mUpperBound) {
			std::ostringstream lOSS;
			lOSS << "In BitStr::BitString::convertBin2Dec(): ";
			lOSS << "the lower bound value of the " << uint2ordinal(i + 1);
			lOSS << " key (" << inKeys[i].mLowerBound;
			lOSS << ") is bigger or equal to the associated upper bound (";
			lOSS << inKeys[i].mUpperBound << ")!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		if((inKeys[i].mEncoding < 1) || (inKeys[i].mEncoding >= 8 * sizeof(EncodingType))) {
			std::ostringstream lOSS;
			lOSS << "In BitStr::BitString::convertBin2Dec(): the ";
			lOSS << uint2ordinal(i + 1) << " encoding value (" << inKeys[i].mEncoding;
			lOSS << ") is not in the valid interval (which is [1,";
			lOSS << (8 * sizeof(EncodingType)) - 1 << "])!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decodes a binary bit string into real numbers, one per key.
 *  \param inKeys Decoding keys, in the order of the bits.
 *  \param inBitString Bits to decode, binary coded; it must hold at least the
 *    total number of bits of the keys (not checked).
 *  \param outVector Resized to the number of keys and filled with the decoded values.
 *  \throw Beagle::RunTimeException If a key's lower bound is not smaller than
 *    its upper bound, or if its number of bits is not in [1, 63] (in every
 *    build since 4.0; Debug builds only before).
 *
 *  Each group of bits is read as an unsigned integer, most significant bit first,
 *  and mapped linearly onto the key's interval; see the class description.
 */
void BitStr::BitString::convertBin2Dec(const BitStr::BitString::DecodingKeyVector& inKeys,
                                       const std::vector<bool>&                    inBitString,
                                       std::vector<double>&                        outVector)
{
	Beagle_StackTraceBeginM();
	checkDecodingKeys(inKeys);
	outVector.resize(inKeys.size());
	std::vector<bool>::const_iterator lBit = inBitString.begin();
	for(unsigned int j = 0; j < inKeys.size(); j++) {
		EncodingType lGene = 0;
		for(unsigned int k = 0; k < inKeys[j].mEncoding; ++k) {
			lGene <<= 1;
			lGene |= ((*lBit++) ? 1 : 0);
		}
		EncodingType lDiv = ~0;
		lDiv <<= inKeys[j].mEncoding;
		lDiv = ~lDiv;
		double lTempVal = double(lGene) / double(lDiv);
		outVector[j] =
			inKeys[j].mLowerBound + (lTempVal * (inKeys[j].mUpperBound - inKeys[j].mLowerBound));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Converts each group of a Gray-coded bit string to binary.
 *  \param inKeys Decoding keys; only their numbers of bits are used, to find
 *    where each group starts.
 *  \param inGrayBitString Gray-coded bits.
 *  \param outBinBitString Resized to the length of \p inGrayBitString and filled
 *    with the binary bits; positions past the keys' total are not written.
 *
 *  Within each group, the first binary bit is the first Gray bit, and each next
 *  binary bit is the exclusive or of the Gray bit and the previous binary bit.
 */
void BitStr::BitString::convertGray2Bin(const BitStr::BitString::DecodingKeyVector& inKeys,
                                        const std::vector<bool>&                    inGrayBitString,
                                        std::vector<bool>&                          outBinBitString)
{
	Beagle_StackTraceBeginM();
	outBinBitString.resize(inGrayBitString.size());
	unsigned int lPosBS = 0;
	for(unsigned int i = 0; i < inKeys.size(); ++i) {
		for(unsigned int j = 0; j < inKeys[i].mEncoding; ++j) {
			if(j == 0)
				outBinBitString[lPosBS] = inGrayBitString[lPosBS];
			else
				outBinBitString[lPosBS] =
					((bool)inGrayBitString[lPosBS] != (bool)outBinBitString[lPosBS - 1]);
			++lPosBS;
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Copies the bits of another bit string into this one.
 *  \param inOriginal Bit string to copy; must be a Beagle::BitStr::BitString.
 *  \param ioSystem Evolutionary system (unused).
 */
void BitStr::BitString::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const BitStr::BitString& lOriginal = castObjectT<const BitStr::BitString&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decodes the bit string, binary coded, into real numbers.
 *  \param inKeys Decoding keys, one per number, in the order of the bits.
 *  \param outVector Resized to the number of keys and filled with the decoded values.
 *  \throw Beagle::RunTimeException If the keys' total number of bits differs
 *    from the string length, or if a key is invalid (in every build since 4.0;
 *    Debug builds only before).
 *
 *  See the class description for the decoding and a worked example.
 */
void BitStr::BitString::decode(const BitStr::BitString::DecodingKeyVector& inKeys,
                               std::vector<double>&                        outVector) const
{
	Beagle_StackTraceBeginM();
	unsigned int lNbBits = 0;
	for(unsigned int i = 0; i < inKeys.size(); i++) lNbBits += inKeys[i].mEncoding;
	if(lNbBits != size()) {
		std::ostringstream lOSS;
		lOSS << "In BitStr::BitString::decode(): ";
		lOSS << "The total number of bits specified by the encoding keys (";
		lOSS << lNbBits;
		lOSS << ") is different from the number of bits of the genotype string (";
		lOSS << size();
		lOSS << ") !";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}

	checkDecodingKeys(inKeys);
	decodeChecked<false>(inKeys, (*this), outVector);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decodes the bit string, Gray coded, into real numbers.
 *  \param inKeys Decoding keys, one per number, in the order of the bits.
 *  \param outVector Resized to the number of keys and filled with the decoded values.
 *  \throw Beagle::RunTimeException If the keys' total number of bits differs
 *    from the string length, or if a key is invalid (in every build since 4.0;
 *    Debug builds only before).
 *
 *  Converts each group from Gray code to binary, then decodes it as decode()
 *  does; see the class description. Since 4.1 the conversion is done while
 *  reading the bits, in one pass and without a temporary string; the values
 *  are those of convertGray2Bin() followed by convertBin2Dec().
 */
void BitStr::BitString::decodeGray(const BitStr::BitString::DecodingKeyVector& inKeys,
                                   std::vector<double>&                        outVector) const
{
	Beagle_StackTraceBeginM();
	unsigned int lNbBits = 0;
	for(unsigned int i = 0; i < inKeys.size(); i++) lNbBits += inKeys[i].mEncoding;

	if(lNbBits != size()) {
		std::ostringstream lOSS;
		lOSS << "In BitStr::BitString::decodeGray(): ";
		lOSS << "the total number of bits specified by the encoding keys (";
		lOSS << lNbBits;
		lOSS << ") is different from the number of bits of the genotype string (";
		lOSS << size();
		lOSS << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}

	checkDecodingKeys(inKeys);
	decodeChecked<true>(inKeys, (*this), outVector);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the number of bits.
 *  \return Length of the string.
 */
unsigned int BitStr::BitString::getSize() const
{
	Beagle_StackTraceBeginM();
	return size();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the genotype, `BitStr-BitString`.
 *  \return The type name, written in the `type` attribute of the XML element.
 */
const std::string& BitStr::BitString::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("BitStr-BitString");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Exchanges the bits at two positions.
 *  \param inI Index of the first bit; must be smaller than the length (checked in
 *    Debug builds).
 *  \param inJ Index of the second bit; same condition.
 */
void BitStr::BitString::swap(unsigned int inI, unsigned int inJ)
{
	Beagle_StackTraceBeginM();
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inI), static_cast<long>(size()) - 1);
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inJ), static_cast<long>(size()) - 1);
	std::vector<bool>::swap((*this)[inI], (*this)[inJ]);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two bit strings are equal.
 *  \param inRightObj Bit string to compare with; must be a Beagle::BitStr::BitString.
 *  \return True if both strings have the same length and the same bits.
 */
bool BitStr::BitString::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const BitStr::BitString& lRightBS = castObjectT<const BitStr::BitString&>(inRightObj);
	if(size() != lRightBS.size()) return false;
	return std::equal(begin(), end(), lRightBS.begin());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this bit string comes before another one.
 *  \param inRightObj Bit string to compare with; must be a Beagle::BitStr::BitString.
 *  \return True if, over the length of the shorter string, the bits of this one
 *    are lexicographically smaller (0 before 1).
 *
 *  Positions past the shorter length are ignored, so a string and a longer one
 *  that starts with it are not ordered either way.
 */
bool BitStr::BitString::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const BitStr::BitString& lRightBS = castObjectT<const BitStr::BitString&>(inRightObj);
	unsigned int             lSizeCompared = minOf<unsigned int>(size(), lRightBS.size());
	return std::lexicographical_compare(begin(), begin() + lSizeCompared,
	                                    lRightBS.begin(), lRightBS.begin() + lSizeCompared);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the bit string from a `Genotype` XML element.
 *  \param inIter XML node of the `Genotype` element.
 *  \param ioContext Evolutionary context (unused).
 *  \throw Beagle::IOException If the node is not a `Genotype` element, if its
 *    `type` attribute is present and is neither getType() nor `GA-BitString`,
 *    if its content is not text, or if the text holds a character other than
 *    0, 1 and whitespace.
 *
 *  The previous bits are discarded; the new length is the number of digits read,
 *  the `size` attribute is not used. An element without content gives an empty
 *  string. See the class description for the format.
 */
void BitStr::BitString::readWithContext(Beagle::XML::ConstIterator inIter, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Genotype")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Genotype> expected!");
	}
	std::string lGenotypeType = inIter->getAttribute("type");
	if((lGenotypeType.empty() == false) && (lGenotypeType != getType()) && (lGenotypeType != "GA-BitString")) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lGenotypeType << "' mismatch type of the genotype '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
	if(!lChild) {   // An empty genotype is written with no content.
		clear();
		return;
	}
	if(lChild->getType() != Beagle::XML::eString) {
		throw Beagle_IOExceptionNodeM(*lChild, "expected content for the bit string!");
	}

	clear();
	// Characters read as `std::istream >> char` did: white space skipped, a NUL ends the string.
	const std::string& lValue = lChild->getValue();
	reserve(lValue.size());
	for(std::string::size_type i = 0; i < lValue.size(); ++i) {
		const char lBuf = lValue[i];
		if((lBuf == ' ') || (lBuf == '\t') || (lBuf == '\n') || (lBuf == '\v') || (lBuf == '\f') || (lBuf == '\r')) continue;
		if(lBuf == '\0') break;
		if((lBuf != '0') && (lBuf != '1')) {
			throw Beagle_IOExceptionNodeM(*lChild, "bit string value is not 0 or 1!");
		}
		push_back(lBuf == '1');
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `size` attribute and the bits of the string.
 *  \param ioStreamer XML streamer, positioned in the open `Genotype` element.
 *  \param inIndent Whether XML output should be indented (unused: the bits are
 *    one text node).
 *
 *  Called by Beagle::Genotype::write(), which opens the element and writes its
 *  `type` attribute. The bits are written as one string of 0 and 1 characters,
 *  first bit first.
 */
void BitStr::BitString::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("size", uint2str(size()));
	std::string lBits(size(), '0');
	for(unsigned int i = 0; i < size(); i++)
		if((*this)[i]) lBits[i] = '1';
	ioStreamer.insertStringContent(lBits);
	Beagle_StackTraceEndM();
}
