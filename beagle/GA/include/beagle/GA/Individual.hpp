/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/GA/Individual.hpp
 *  \brief  Definition of the class GA::Individual.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#ifndef Beagle_GA_Individual_hpp
#define Beagle_GA_Individual_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Individual.hpp"
#include "beagle/IndividualAllocT.hpp"
#include "beagle/GA/BitString.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \class Individual beagle/GA/Individual.hpp "beagle/GA/Individual.hpp"
 *  \brief An individual inherits from a bag of genotypes and has a fitness member.
 *  \ingroup GAF
 *  \ingroup GAPop
 */
class Individual : public Beagle::Individual {

public:

  //! Individual allocator type.
  typedef IndividualAllocT<Beagle::GA::Individual,Beagle::Individual::Alloc,
                           Beagle::GA::BitString::Alloc>
           Alloc;
  //! Individual handle type.
  typedef PointerT<Beagle::GA::Individual,Beagle::Individual::Handle>
          Handle;
  //! Individual bag type.
  typedef ContainerT<Beagle::GA::Individual,Beagle::Individual::Bag>
          Bag;

           Individual();
  explicit Individual(Fitness::Alloc::Handle inFitnessAlloc);
  explicit Individual(Fitness::Alloc::Handle inFitnessAlloc,
                      GA::BitString::Alloc::Handle inBitStringAlloc,
                      unsigned int inN=0);
  virtual ~Individual() { }

  /*!
   *  \brief Acces to a constant handle the Nth bit string of the GA::Individual.
   *  \param inN Indice of the GA::BitString to get
   *  \return Constant pointer (BitString::Handle) at the indice N.
   */
  inline const GA::BitString::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<GA::BitString>( std::vector<Pointer>::operator[](inN) );
  }

  /*!
   *  \brief Acces to an handle the Nth bit string of the GA::Individual.
   *  \param inN Indice of the GA::BitString to get
   *  \return Pointer (BitString::Handle) at the indice N.
   */
  inline GA::BitString::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<GA::BitString>( std::vector<Pointer>::operator[](inN) );
  }

  /*!
   *  \brief Get the bit string data type allocator.
   *  \return An handle to the bit string type allocator.
   */
  inline const GA::BitString::Alloc::Handle getTypeAlloc() const
  {
    return castHandleT<GA::BitString::Alloc>(Beagle::Individual::getTypeAlloc());
  }

  /*!
   *  \brief Get the bit string data type allocator.
   *  \return An handle to the bit string type allocator.
   */
  inline GA::BitString::Alloc::Handle getTypeAlloc()
  {
    return castHandleT<GA::BitString::Alloc>(Beagle::Individual::getTypeAlloc());
  }

  /*!
   *  \brief Set the bit string data type allocator.
   *  \param inTypeAlloc An handle to the new bit string type allocator.
   */
  inline void setTypeAlloc(GA::BitString::Alloc::Handle inTypeAlloc)
  {
    Beagle::Individual::setTypeAlloc(inTypeAlloc);
  }

};

}
}

#endif // Beagle_GA_Individual_hpp
