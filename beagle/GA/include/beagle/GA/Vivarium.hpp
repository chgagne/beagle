/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/GA/Vivarium.hpp
 *  \brief   Definition of the class GA::Vivarium.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/06/12 16:47:44 $
 */

#ifndef Beagle_GA_Vivarium_hpp
#define Beagle_GA_Vivarium_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Vivarium.hpp"
#include "beagle/GA/Deme.hpp"


namespace Beagle {
namespace GA {

/*!
 *  \brief GA vivarium with default constructor.
 */
class Vivarium : public Beagle::Vivarium {

public:

  // Nested standard Beagle Object types
  //! Vivarium allocator type.
  typedef ContainerAllocatorT<Vivarium,Beagle::Vivarium::Alloc,Deme::Alloc>
          Alloc;
  //! Vivarium handle type.
  typedef PointerT<Vivarium,Beagle::Vivarium::Handle>
          Handle;
  //! Vivarium bag type.
  typedef ContainerT<Vivarium,Beagle::Vivarium::Bag>
          Bag;

           Vivarium();
  explicit Vivarium(GA::Deme::Alloc::Handle inDemeAlloc,
                    unsigned int inN=0);
  explicit Vivarium(GA::Deme::Alloc::Handle inDemeAlloc,
                    unsigned int inN,
                    const GA::Deme& inModel);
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
   *  \param An handle to the new deme type allocator.
   */
  inline void setTypeAlloc(GA::Deme::Alloc::Handle inTypeAlloc)
  {
    Beagle::Vivarium::setTypeAlloc(inTypeAlloc);
  }

};

}
}

#endif // Beagle_GA_Vivarium_hpp
