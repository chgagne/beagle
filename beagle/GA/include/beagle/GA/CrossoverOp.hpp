/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/GA/CrossoverOp.hpp
 *  \brief  Definition of the class GA::CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.9 $
 *  $Date: 2002/07/04 19:24:22 $
 */

#ifndef Beagle_GA_CrossoverOp_hpp
#define Beagle_GA_CrossoverOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/CrossoverOp.hpp"
#include "beagle/GA/Individual.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \brief GA crossover operator class.
 */
class CrossoverOp : public Beagle::CrossoverOp {

public:

  //! GA::CrossoverOp allocator type.
  typedef AllocatorT<CrossoverOp,Beagle::CrossoverOp::Alloc>
          Alloc;
  //! GA::CrossoverOp handle type.
  typedef PointerT<CrossoverOp,Beagle::CrossoverOp::Handle>
          Handle;
  //! GA::CrossoverOp bag type.
  typedef ContainerT<CrossoverOp,Beagle::CrossoverOp::Bag>
          Bag;

  explicit CrossoverOp(std::string inName="GA-CrossoverOp");
  virtual ~CrossoverOp() { }

  virtual void initialize(System& ioSystem);
  virtual void mate(Beagle::Individual& ioIndiv1, Context& ioContext1,
                    Beagle::Individual& ioIndiv2, Context& ioContext2);

protected:
  Float::Handle mGeneMatingProba;  //!< Genotype crossover probability.

};

}
}

#endif // Beagle_GA_CrossoverOp_hpp
