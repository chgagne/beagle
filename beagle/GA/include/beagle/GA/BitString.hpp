/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */

/*!
 *  \file    GA/BitString.hpp
 *  \brief   Definition of the type GA::BitString.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 19, 2002
 *
 *  $Id: BitString.hpp,v 1.3 2002/03/20 21:00:07 cgagne Exp cgagne $
 */

#ifndef Beagle_GA_BitString_hpp
#define Beagle_GA_BitString_hpp

#include <vector>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/Bag.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/Genotype.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \brief The GA genotype class, a bit string.
 */
class BitString : public Genotype,
                  public std::vector<bool> {

public:

  /*!
   *  \brief Decoding key to tranform a bit string genotype into a vector of numbers.
   */
  struct DecodingKey {
    long double  mLowerBound;  //!< Lower bound of the encoded value.
    long double  mUpperBound;  //!< Upper bound of the encoded value.
    unsigned int mEncoding;    //!< Encoding of the value, in bits.

    /*!
     *  \brief Construct a decoding key.
     *  \param inLowerBound Lower bound of the encoded value.
     *  \param inUpperBound Upper bound of the encoded value.
     *  \param inEncoding Encoding of the value (in bits).
     */
    DecodingKey(long double  inLowerBound=0.0,
                long double  inUpperBound=1.0,
                unsigned int inEncoding=1) :
      mLowerBound(inLowerBound),
      mUpperBound(inUpperBound),
      mEncoding(inEncoding)
    { }
  };

  // Nested standard Beagle Object types
  //! BitString allocator type.
  typedef AllocatorT<BitString,Genotype::Alloc>
          Alloc;
  //! BitString handle type.
  typedef PointerT<BitString,Genotype::Handle>
          Handle;
  //! BitString mixed bag type.
  typedef BagT<BitString,Genotype::MixedBag>
          MixedBag;
  //! BitString uniform bag type.
  typedef UniformBagT<BitString,Genotype::UnifBag>
          UnifBag;


  explicit BitString(unsigned int inSize=0, bool inModel=false);
  virtual ~BitString() { }  //!< Destruct a bit string.

          void decode(const std::vector<DecodingKey>& inKeys,
                      std::vector<long double>& outVector) const;
  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

};

}
}

#endif // Beagle_GA_BitString_hpp
