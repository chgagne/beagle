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
 */

/*!
 *  \file   beagle/MutationOp.hpp
 *  \brief  Definition of the class MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.14 $
 *  $Date: 2003/04/16 20:17:58 $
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
#include "beagle/ContainerT.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/Float.hpp"
#include "beagle/Individual.hpp"

namespace Beagle {

/*!
 *  \class MutationOp beagle/MutationOp.hpp "beagle/MutationOp.hpp"
 *  \brief Abstract mutation operator class.
 *  \ingroup ECF
 *  \ingroup Op
 */
class MutationOp : public Operator {

public:

  //! MutationOp allocator type.
  typedef AbstractAllocT<MutationOp,Operator::Alloc>
          Alloc;
  //! MutationOp handle type.
  typedef PointerT<MutationOp,Operator::Handle>
          Handle;
  //! MutationOp bag type.
  typedef ContainerT<MutationOp,Operator::Bag>
          Bag;

  explicit MutationOp(std::string inName="MutationOp");
  virtual ~MutationOp() { }

  /*!
   *  \brief Return the mutation probability of the operator.
   *  \return Mutation probability Float handle.
   */
  inline Float::Handle getMutationProbability() const
  {
    return mMutationProba;
  }

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

  /*!
   *  \brief Mutate an individual.
   *  \param ioIndividual Individual to mutate.
   *  \param ioContext Context of the evolution.
   *  \return True if the individual is effectively mutated, false if not.
   */
  virtual bool mutate(Individual& ioIndividual, Context& ioContext) = 0;

protected:
  Float::Handle mMutationProba;  //!< Individual mutation probability.

};

}

#endif // Beagle_MutationOp_hpp
