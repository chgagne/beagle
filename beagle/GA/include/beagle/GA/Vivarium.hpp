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
 *  \file   beagle/GA/Vivarium.hpp
 *  \brief  Definition of the class GA::Vivarium.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.16 $
 *  $Date: 2003/09/18 15:55:14 $
 */

/*!
 *  \defgroup GAPop GA Population
 *  \ingroup GAF
 *  \brief Genetic algorithms population components, part of the GA framework.
 */
 
#ifndef Beagle_GA_Vivarium_hpp
#define Beagle_GA_Vivarium_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Vivarium.hpp"
#include "beagle/VivariumAlloc.hpp"
#include "beagle/VivariumAllocT.hpp"
#include "beagle/GA/Deme.hpp"


namespace Beagle {
namespace GA {

/*!
 *  \class Vivarium beagle/GA/Vivarium.hpp "beagle/GA/Vivarium.hpp"
 *  \brief GA vivarium with default constructor.
 *  \ingroup GAF
 *  \ingroup GAPop
 */
class Vivarium : public Beagle::Vivarium {

public:

  //! Vivarium allocator type.
  typedef VivariumAllocT<Vivarium,Beagle::Vivarium::Alloc,GA::Deme::Alloc>
          Alloc;
  //! Vivarium handle type.
  typedef PointerT<Vivarium,Beagle::Vivarium::Handle>
          Handle;
  //! Vivarium bag type.
  typedef ContainerT<Vivarium,Beagle::Vivarium::Bag>
          Bag;

           Vivarium();
  explicit Vivarium(Stats::Alloc::Handle inStatsAlloc,
                    GA::Deme::Alloc::Handle inDemeAlloc=NULL,
                    unsigned int inN=0);
  virtual ~Vivarium() { }

  /*!
   *  \brief Access to the nth GA deme handle.
   *  \param inN Indice of the GA deme handle to get.
   *  \return GA deme handle at the index n.
   */
  inline const GA::Deme::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<GA::Deme>(std::vector<Pointer>::operator[](inN));
  }

  /*!
   *  \brief Access to the nth GA deme handle.
   *  \param inN Indice of the GA deme handle to get.
   *  \return GA deme handle at the index n.
   */
  inline GA::Deme::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<GA::Deme>(std::vector<Pointer>::operator[](inN));
  }

  /*!
   *  \brief Get the deme data type allocator.
   *  \return An handle to the deme type allocator.
   */
  inline const GA::Deme::Alloc::Handle getTypeAlloc() const
  {
    return castHandleT<GA::Deme::Alloc>(Beagle::Vivarium::getTypeAlloc());
  }

  /*!
   *  \brief Get the deme data type allocator.
   *  \return An handle to the deme type allocator.
   */
  inline GA::Deme::Alloc::Handle getTypeAlloc()
  {
    return castHandleT<GA::Deme::Alloc>(Beagle::Vivarium::getTypeAlloc());
  }

  /*!
   *  \brief Set the deme data type allocator.
   *  \param inTypeAlloc An handle to the new deme type allocator.
   */
  inline void setTypeAlloc(GA::Deme::Alloc::Handle inTypeAlloc)
  {
    Beagle::Vivarium::setTypeAlloc(inTypeAlloc);
  }

};

}
}

#endif // Beagle_GA_Vivarium_hpp
