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
 *  \file    beagle/GA/EvaluationOp.hpp
 *  \brief   Definition of the class GA::EvaluationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 16:47:43 $
 */

#ifndef Beagle_GA_EvaluationOp_hpp
#define Beagle_GA_EvaluationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/EvaluationOp.hpp"
#include "beagle/GA/Individual.hpp"


namespace Beagle {
namespace GA {

/*!
 *  \brief Abstract GA evaluation operator class.
 */
class EvaluationOp : public Beagle::EvaluationOp {

public:

  // Standard Beagle Object member types
  //! GA::EvaluationOp allocator type.
  typedef AbstractAllocT<EvaluationOp,Beagle::EvaluationOp::Alloc>
          Alloc;
  //! GA::EvaluationOp handle type.
  typedef PointerT<EvaluationOp,Beagle::EvaluationOp::Handle>
          Handle;
  //! GA::EvaluationOp bag type.
  typedef ContainerT<EvaluationOp,Beagle::EvaluationOp::Bag>
          Bag;

  explicit EvaluationOp(std::string inName=std::string("GA-EvaluationOp"));
  virtual ~EvaluationOp() { }

  virtual Fitness::Handle evaluate(Beagle::Individual& inIndividual, Context& ioContext);

  /*!
   *  \brief Evaluate the fitness of the given GA individual.
   *  \param inIndividual Current GA individual to evaluate.
   *  \param ioContext Evolutionary context.
   *  \return Handle to the fitness value of the GA individual.
   */
  virtual Fitness::Handle evaluate(GA::Individual& inIndividual, Context& ioContext) = 0;

};

}
}

#endif // Beagle_GA_EvaluationOp_hpp
