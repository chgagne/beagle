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
 *  \file    beagle/GP/Individual.hpp
 *  \brief   Definition of the class GP::Individual.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.9 $
 *  $Date: 2002/06/12 16:47:49 $
 */

#ifndef Beagle_GP_Individual_hpp
#define Beagle_GP_Individual_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Individual.hpp"
#include "beagle/IndividualAllocT.hpp"
#include "beagle/GP/Tree.hpp"

namespace Beagle {
namespace GP {

/*!
 *  \brief An individual inherits from a uniform bag of genotypes and has a fitness member.
 */
class Individual : public Beagle::Individual {

public:

  // Nested standard Beagle Object types.
  //! GP::Individual allocator type.
  typedef IndividualAllocT<GP::Individual,Beagle::Individual::Alloc,GP::Tree::Alloc>
          Alloc;
  //! GP::Individual handle type.
  typedef PointerT<GP::Individual,Beagle::Individual::Handle>
          Handle;
  //! GP::Individual bag type.
  typedef ContainerT<GP::Individual,Beagle::Individual::Bag>
          Bag;

  explicit Individual(Fitness::Alloc::Handle inFitnessAlloc,
                      GP::Tree::Alloc::Handle inTreeAlloc=NULL,
                      unsigned int inN=0);
  explicit Individual(Fitness::Alloc::Handle inFitnessAlloc,
                      GP::Tree::Alloc::Handle inTreeAlloc,
                      unsigned int inN,
                      const GP::Tree& inModel);
  virtual ~Individual() { }

  /*!
   *  \brief Acces to a constant handle the nth tree of the GP::Individual.
   *  \param inN Indice of the GP::Tree to get
   *  \return Constant pointer (GP::Tree::Handle) at the indice N.
   */
  inline const GP::Tree::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<GP::Tree>(std::vector<Pointer>::operator[](inN));
  }

  /*!
   *  \brief Acces to an handle the nth tree of the GP::Individual.
   *  \param inN Indice of the GP::Tree to get.
   *  \return Pointer (GP::Tree::Handle) at the indice N.
   */
  inline GP::Tree::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return castHandleT<GP::Tree>(std::vector<Pointer>::operator[](inN));
  }

  /*!
   *  \brief Get the tree data type allocator.
   *  \return An handle to the tree type allocator.
   */
  inline const GP::Tree::Alloc::Handle getTypeAlloc() const
  {
    return castHandleT<GP::Tree::Alloc>(Beagle::Individual::getTypeAlloc());
  }

  /*!
   *  \brief Get the tree data type allocator.
   *  \return An handle to the tree type allocator.
   */
  inline GP::Tree::Alloc::Handle getTypeAlloc()
  {
    return castHandleT<GP::Tree::Alloc>(Beagle::Individual::getTypeAlloc());
  }

  /*!
   *  \brief Set the tree data type allocator.
   *  \param An handle to the new tree type allocator.
   */
  inline void setTypeAlloc(GP::Tree::Alloc::Handle inTypeAlloc)
  {
    Beagle::Individual::setTypeAlloc(inTypeAlloc);
  }

  virtual void read(InputStream& ioIS);
          void run(GP::Datum& outResult, GP::Context& ioContext);
  virtual void readWithContext(InputStream& ioIS, GP::Context& ioContext);

  Individual() { }  //!< Prohibited constructor!

};

}
}

#endif // Beagle_GP_Individual_hpp
