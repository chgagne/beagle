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
 *  \file   beagle/GA/EvaluationOp.hpp
 *  \brief  Definition of the class GA::EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.15 $
 *  $Date: 2003/09/18 15:55:14 $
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
 *  \class EvaluationOp beagle/GA/EvaluationOp.hpp "beagle/GA/EvaluationOp.hpp"
 *  \brief Abstract GA evaluation operator class.
 *  \ingroup GAF
 *  \ingroup GAOp
 */
class EvaluationOp : public Beagle::EvaluationOp {

public:

  //! GA::EvaluationOp allocator type.
  typedef AbstractAllocT<EvaluationOp,Beagle::EvaluationOp::Alloc>
          Alloc;
  //! GA::EvaluationOp handle type.
  typedef PointerT<EvaluationOp,Beagle::EvaluationOp::Handle>
          Handle;
  //! GA::EvaluationOp bag type.
  typedef ContainerT<EvaluationOp,Beagle::EvaluationOp::Bag>
          Bag;

  explicit EvaluationOp(std::string inName="GA-EvaluationOp");
  virtual ~EvaluationOp() { }

  virtual Fitness::Handle evaluate(Beagle::Individual& inIndividual, Context& ioContext);

  /*!
   *  \brief  Evaluate the fitness of the given GA individual.
   *  \param  inIndividual Current GA individual to evaluate.
   *  \param  ioContext Evolutionary context.
   *  \return Handle to the fitness value of the GA individual.
   */
  virtual Fitness::Handle evaluate(GA::Individual& inIndividual, Context& ioContext) = 0;

};

}
}

#endif // Beagle_GA_EvaluationOp_hpp
