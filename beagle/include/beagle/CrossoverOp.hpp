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
 *  \file    CrossoverOp.hpp
 *  \brief   Definition of the class CrossoverOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 15, 2002
 *
 *  $Id: CrossoverOp.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_CrossoverOp_hpp
#define Beagle_CrossoverOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/AbstractUnifBagT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Abstract crossover operator class.
 */
class CrossoverOp : public Operator {

public:

  // Standard Beagle Object member types
  //! CrossoverOp allocator type.
  typedef AbstractAllocT<CrossoverOp,Operator::Alloc>
          Alloc;
  //! CrossoverOp handle type.
  typedef PointerT<CrossoverOp,Operator::Handle>
          Handle;
  //! CrossoverOp mixed bag type.
  typedef BagT<CrossoverOp,Operator::MixedBag>
          MixedBag;
  //! CrossoverOp uniform bag type.
  typedef AbstractUnifBagT<CrossoverOp,Operator::UnifBag>
          UnifBag;

  explicit CrossoverOp(std::string inName=std::string("CrossoverOp"));
  virtual ~CrossoverOp() { }  //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

  /*!
   *  \brief Mate two individuals for a crossover.
   *  \param ioIndiv1   First individual to mate.
   *  \param ioContext1 Evolutionary context of the first individual.
   *  \param ioIndiv2   Second individual to mate.
   *  \param ioContext2 Evolutionary context of the second individual.
   */
  virtual void mate(Individual& ioIndiv1, Context& ioContext1,
                    Individual& ioIndiv2, Context& ioContext2) = 0;

protected:
  Float::Handle mMatingProba;  //!< The single individual mating probability.

};

}

#endif // Beagle_CrossoverOp_hpp
