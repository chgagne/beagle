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
 *  \file   beagle/GA/CrossoverOp.hpp
 *  \brief  Definition of the class GA::CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.17 $
 *  $Date: 2003/09/18 15:55:14 $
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
 *  \class CrossoverOp beagle/GA/CrossoverOp.hpp "beagle/GA/CrossoverOp.hpp"
 *  \brief GA crossover operator class.
 *  \ingroup GAF
 *  \ingroup GAOp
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

  explicit CrossoverOp(std::string inMatingPbName="ga.cx.prob",
                       std::string inName="GA-CrossoverOp");
  virtual ~CrossoverOp() { }

  virtual void initialize(System& ioSystem);
  virtual bool mate(Beagle::Individual& ioIndiv1, Context& ioContext1,
                    Beagle::Individual& ioIndiv2, Context& ioContext2);

};

}
}

#endif // Beagle_GA_CrossoverOp_hpp
