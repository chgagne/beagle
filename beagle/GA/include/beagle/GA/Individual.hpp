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
 *  \file    GA/Individual.hpp
 *  \brief   Definition of the class GA::Individual.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 19, 2002
 *
 *  $Id: Individual.hpp,v 1.5 2002/03/18 19:55:00 cgagne Exp cgagne $
 */

#ifndef Beagle_GA_Individual_hpp
#define Beagle_GA_Individual_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/UnifBagAllocT.hpp"
#include "beagle/Individual.hpp"
#include "beagle/IndividualAllocT.hpp"
#include "beagle/GA/BitString.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \brief An individual inherits from a uniform bag of genotypes and has a fitness member.
 */
class Individual : public Beagle::Individual {

public:

  // Nested standard Beagle Object types
  //! Individual allocator type.
  typedef IndividualAllocT<Beagle::GA::Individual,Beagle::Individual::Alloc,
                           Beagle::GA::BitString::Alloc>
           Alloc;
  //! Individual handle type.
  typedef PointerT<Beagle::GA::Individual,Beagle::Individual::Handle>
          Handle;
  //! Individual mixed bag type.
  typedef BagT<Beagle::GA::Individual,Beagle::Individual::MixedBag>
          MixedBag;
  //! Individual uniform bag type.
  typedef UniformBagT<Beagle::GA::Individual,Beagle::Individual::UnifBag>
          UnifBag;

  explicit Individual(Fitness::Alloc::Handle inFitnessAlloc, unsigned int inN=0,
                      const BitString& inModel=BitString());
  explicit Individual(BitString::Alloc::Handle inBitStringAlloc,
                      Fitness::Alloc::Handle inFitnessAlloc, unsigned int inN=0,
                      const BitString& inModel=BitString());
  virtual ~Individual() { } //!< \brief Destructor.

  /*!
   *  \brief Acces to an handle the Nth bit string of the GA::Individual.
   *  \param inN Indice of the GA::BitString to get
   *  \return Pointer (BitString::Handle) at the indice N.
   */
  inline BitString::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return object_cast<BitString>( std::vector<Pointer>::operator[](inN) );
  }

  /*!
   *  \brief Acces to a constant handle the Nth bit string of the GA::Individual.
   *  \param inN Indice of the GA::BitString to get
   *  \return Constant pointer (BitString::Handle) at the indice N.
   */
  inline const BitString::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return object_cast<BitString>( std::vector<Pointer>::operator[](inN) );
  }

  Individual() { }  //!< \brief  Prohibited constructor!

};

}
}

#endif // Beagle_GA_Individual_hpp
