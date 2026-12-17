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
 *  \file   Beagle/Core/HashString.hpp
 *  \brief  Definition of the class HashString.
 *  \author Christian Gagne
 *
 *  Declares Beagle::HashString, the string hash function of the library's hash
 *  maps and sets, and the helper macro get16bits.
 */

#ifndef Beagle_Core_HashString_hpp
#define Beagle_Core_HashString_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"

#ifdef BEAGLE_HAVE_STDINT_H
#include "stdint.h"
#else // BEAGLE_HAVE_STDINT_H
//! Fallback for a compiler without \c stdint.h (never used: config.hpp always defines BEAGLE_HAVE_STDINT_H).
#define uint8_t unsigned char
//! Fallback for a compiler without \c stdint.h (never used).
#define uint16_t unsigned short
//! Fallback for a compiler without \c stdint.h (never used).
#define uint32_t unsigned int
#endif // BEAGLE_HAVE_STDINT_H

/*!
 *  \def get16bits
 *  \brief Reads two bytes at address \p d as a little-endian 16-bit unsigned value.
 *  \param d Pointer to the two bytes.
 *
 *  With BEAGLE_WORDS_BIGENDIAN the bytes are assembled one by one; otherwise they
 *  are read with one (possibly unaligned) 16-bit load, which gives the same value
 *  on a little-endian machine. The build never defines BEAGLE_WORDS_BIGENDIAN,
 *  so on a big-endian machine the hash values would differ from those of a
 *  little-endian one. The macro is defined in every file that includes this
 *  header.
 */
#ifdef BEAGLE_WORDS_BIGENDIAN
#define get16bits(d) ((((uint32_t)(((const uint8_t*)(d))[1])) << 8) + (uint32_t)(((const uint8_t*)(d))[0]))
#else // BEAGLE_WORDS_BIGENDIAN
#define get16bits(d) (*((const uint16_t*)(d)))
#endif // BEAGLE_WORDS_BIGENDIAN

/*
#ifdef BEAGLE_HAVE_STDTR1_UNORDEREDMAP
  #include <tr1/unordered_map>
#else
  #ifdef BEAGLE_HAVE_STD_UNORDEREDMAP
    #include <unordered_map>
  #endif // BEAGLE_HAVE_STD_UNORDEREDMAP
#endif //BEAGLE_HAVE_STDTR1_UNORDEREDMAP
*/
namespace Beagle
{

/*!
 *  \class HashString Beagle/Core/HashString.hpp "Beagle/Core/HashString.hpp"
 *  \brief Hash function of std::string for the library's unordered maps and sets.
 *  \ingroup Core
 *  \ingroup DataStruct
 *
 *  HashString is the hash functor of the string-keyed hash containers of the
 *  core library: the allocator and concept maps of Beagle::Factory,
 *  Beagle::Map and the component, operator and member maps derived from it,
 *  the item map of Beagle::Stats and a string set of Beagle::System. It implements SuperFastHash by Paul
 *  Hsieh (http://www.azillionmonkeys.com/qed/hash.html).
 *
 *  \par Algorithm
 *  The hash starts at the string length \e n. The string is consumed four bytes
 *  at a time as two 16-bit words \e a and \e b (get16bits): the hash \e h
 *  becomes \f$h + a\f$, then is combined with \e b by
 *  \f$h \leftarrow (h \ll 16) \oplus ((b \ll 11) \oplus h)\f$ and
 *  \f$h \leftarrow h + (h \gg 11)\f$, all on 32 bits. The last 1 to 3 bytes are
 *  mixed in by shorter variants of the same steps, and a final sequence of six
 *  shift-xor and shift-add steps spreads every input bit over the result. An
 *  empty string hashes to 0.
 *
 *  \par
 *  The trailing single bytes are read as \c char, signed on most platforms, so
 *  a byte of 128 or more is sign-extended before it is mixed in, as in the
 *  reference code. The value depends only on the bytes of the string: the order
 *  in which an unordered container lists its elements still depends on the
 *  standard library.
 */

class HashString
{

public:

	//! Constructs the functor; it has no state.
	HashString()
	{ }

	/*!
	 *  \brief Computes the hash value of a string (see the class description).
	 *  \param inString String hashed.
	 *  \return 32-bit hash value; 0 for an empty string.
	 *
	 *  This function is a light adaptation of the SuperFastHash function by
	 *  Paul Hsieh, available online at http://www.azillionmonkeys.com/qed/hash.html.
	 *  Complete copyright of that function is retained by the author.
	 */
	inline unsigned int operator()(const std::string& inString) const
	{
		const char* data = inString.data();
		int         len = (int)inString.size();

		uint32_t hash = len, tmp;
		int      rem;

		if(len <= 0 || data == NULL) return 0;

		rem = len & 3;
		len >>= 2;

		/* Main loop */
		for(; len > 0; len--) {
			hash += get16bits(data);
			tmp = (get16bits(data + 2) << 11) ^ hash;
			hash = (hash << 16) ^ tmp;
			data += 2 * sizeof(uint16_t);
			hash += hash >> 11;
		}

		/* Handle end cases */
		switch(rem) {
			case 3:
				hash += get16bits(data);
				hash ^= hash << 16;
				hash ^= data[sizeof(uint16_t)] << 18;
				hash += hash >> 11;
				break;
			case 2:
				hash += get16bits(data);
				hash ^= hash << 11;
				hash += hash >> 17;
				break;
			case 1:
				hash += *data;
				hash ^= hash << 10;
				hash += hash >> 1;
		}

		/* Force "avalanching" of final 127 bits */
		hash ^= hash << 3;
		hash += hash >> 5;
		hash ^= hash << 4;
		hash += hash >> 17;
		hash ^= hash << 25;
		hash += hash >> 6;

		return hash;
	}
};

}

#endif // Beagle_Core_HashString_hpp
