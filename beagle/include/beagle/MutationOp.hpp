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
 *  \file    MutationOp.hpp
 *  \brief   Definition of the class MutationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 15, 2002
 *
 *  $Id: MutationOp.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_MutationOp_hpp
#define Beagle_MutationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/AbstractUnifBagT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Abstract mutation operator class.
 */
class MutationOp : public Operator {

public:

  // Standard Beagle Object member types
  //! MutationOp allocator type.
  typedef AbstractAllocT<MutationOp,Operator::Alloc>
          Alloc;
  //! MutationOp handle type.
  typedef PointerT<MutationOp,Operator::Handle>
          Handle;
  //! MutationOp mixed bag type.
  typedef BagT<MutationOp,Operator::MixedBag>
          MixedBag;
  //! MutationOp uniform bag type.
  typedef AbstractUnifBagT<MutationOp,Operator::UnifBag>
          UnifBag;

  explicit MutationOp(std::string inName=std::string("MutationOp"));
  virtual ~MutationOp() { }  //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

  /*!
   *  \brief Mutate an individual.
   *  \param ioIndividual Individual to mutate.
   *  \param ioContext Context of the evolution.
   */
  virtual void mutate(Individual& ioIndividual, Context& ioContext) = 0;

protected:
  Float::Handle mMutationProba;  //!< Individual mutation probability.

};

}

#endif // Beagle_MutationOp_hpp
