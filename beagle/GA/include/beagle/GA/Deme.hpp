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
 *  \file   beagle/GA/Deme.hpp
 *  \brief  Definition of the class GA::Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#ifndef Beagle_GA_Deme_hpp
#define Beagle_GA_Deme_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Deme.hpp"
#include "beagle/DemeAlloc.hpp"
#include "beagle/DemeAllocT.hpp"
#include "beagle/ContainerAllocator.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/ContainerAllocatorT.hpp"
#include "beagle/GA/Individual.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \class Deme beagle/GA/Deme.hpp "beagle/GA/Deme.hpp"
 *  \brief A GA deme is a population of GA individual.
 *  \ingroup GAF
 *  \ingroup GAPop
 */
class Deme : public Beagle::Deme {

public:

  //! Deme allocator type.
  typedef DemeAllocT<Deme,Beagle::Deme::Alloc,GA::Individual::Alloc>
          Alloc;
  //! Deme handle type.
  typedef PointerT<Deme,Beagle::Deme::Handle>
          Handle;
  //! Deme bag type.
  typedef ContainerT<Deme,Beagle::Deme::Bag>
          Bag;

           Deme();
  explicit Deme(Stats::Alloc::Handle inStatsAlloc,
                GA::Individual::Alloc::Handle inIndividualAlloc=NULL,
                unsigned int inN=0);
  virtual ~Deme() { }

  /*!
   *  \brief Access to the nth GA individual handle of the GA deme (const version).
   *  \param inN Indice of the GA individual handle to get.
   *  \return GA individual handle at the index n.
   */
  inline const GA::Individual::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<GA::Individual>(std::vector<Pointer>::operator[](inN));
  }

  /*!
   *  \brief Access to the nth GA individual handle of the GA deme.
   *  \param inN Indice of the GA individual handle to get.
   *  \return GA individual handle at the index n.
   */
  inline GA::Individual::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<GA::Individual>(std::vector<Pointer>::operator[](inN));
  }

  /*!
   *  \brief Get the individual data type allocator.
   *  \return An handle to the individual type allocator.
   */
  inline const GA::Individual::Alloc::Handle getTypeAlloc() const
  {
    return castHandleT<GA::Individual::Alloc>(Beagle::Deme::getTypeAlloc());
  }

  /*!
   *  \brief Get the individual data type allocator.
   *  \return An handle to the individual type allocator.
   */
  inline GA::Individual::Alloc::Handle getTypeAlloc()
  {
    return castHandleT<GA::Individual::Alloc>(Beagle::Deme::getTypeAlloc());
  }

  /*!
   *  \brief Set the individual data type allocator.
   *  \return An handle to the new individual type allocator.
   */
  inline void setTypeAlloc(GA::Individual::Alloc::Handle inTypeAlloc)
  {
    Beagle::Deme::setTypeAlloc(inTypeAlloc);
  }

};

}
}

#endif // Beagle_GA_Deme_hpp
