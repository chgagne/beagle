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
 *  \file    GA/CrossoverOp.hpp
 *  \brief   Definition of the class GA::CrossoverOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 20, 2002
 *
 *  $Id: CrossoverOp.hpp,v 1.3 2002/03/18 19:55:00 cgagne Exp cgagne $
 */

#ifndef Beagle_GA_CrossoverOp_hpp
#define Beagle_GA_CrossoverOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/CrossoverOp.hpp"


namespace Beagle {
namespace GA {

/*!
 *  \brief GA crossover operator class.
 */
class CrossoverOp : public Beagle::CrossoverOp {

public:

  // Standard Beagle Object member types
  //! GA::CrossoverOp allocator type.
  typedef AllocatorT<CrossoverOp,Beagle::CrossoverOp::Alloc>
          Alloc;
  //! GA::CrossoverOp handle type.
  typedef PointerT<CrossoverOp,Beagle::CrossoverOp::Handle>
          Handle;
  //! GA::CrossoverOp mixed bag type.
  typedef BagT<CrossoverOp,Beagle::CrossoverOp::MixedBag>
          MixedBag;
  //! GA::CrossoverOp uniform bag type.
  typedef UniformBagT<CrossoverOp,Beagle::CrossoverOp::UnifBag>
          UnifBag;

  explicit CrossoverOp(std::string inName=std::string("GA::CrossoverOp"));
  virtual ~CrossoverOp() { }  //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual void mate(Beagle::Individual& ioIndiv1, Context& ioContext1,
                    Beagle::Individual& ioIndiv2, Context& ioContext2);

protected:
  Float::Handle mGeneMatingProba;  //!< Genotype crossover probability.

};

}
}

#endif // Beagle_GA_CrossoverOp_hpp
