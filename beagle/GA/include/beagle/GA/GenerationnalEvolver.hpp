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
 *  \file    GA/GenerationnalEvolver.hpp
 *  \brief   Definition of the class GA::GenerationnalEvolver.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 25, 2002
 *
 *  $Id: GenerationnalEvolver.hpp,v 1.4 2002/03/18 19:55:00 cgagne Exp cgagne $
 */

#ifndef Beagle_GA_GenerationnalEvolver_hpp
#define Beagle_GA_GenerationnalEvolver_hpp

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
#include "beagle/Evolver.hpp"
#include "beagle/GA/EvaluationOp.hpp"
#include "beagle/TerminationCheckOp.hpp"
#include "beagle/IntegerVector.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \brief Standard GA generationnal evolver class.
 */
class GenerationnalEvolver : public Beagle::Evolver {

public:

  // Standard Beagle Object member types
  //! GA::GenerationnalEvolver allocator type.
  typedef AllocatorT<GenerationnalEvolver,Beagle::Evolver::Alloc>
          Alloc;
  //! GA::GenerationnalEvolver handle type.
  typedef PointerT<GenerationnalEvolver,Beagle::Evolver::Handle>
          Handle;
  //! GA::GenerationnalEvolver mixed bag type.
  typedef BagT<GenerationnalEvolver,Beagle::Evolver::MixedBag>
          MixedBag;
  //! GA::GenerationnalEvolver uniform bag type.
  typedef UniformBagT<GenerationnalEvolver,Beagle::Evolver::UnifBag>
          UnifBag;

  explicit GenerationnalEvolver(GA::EvaluationOp::Handle inEvalOp,
                                IntegerVector inBitStringSize);
  explicit GenerationnalEvolver(GA::EvaluationOp::Handle inEvalOp,
                                Beagle::TerminationCheckOp::Handle inTermOp,
                                IntegerVector inBitStringSize);
  virtual ~GenerationnalEvolver() { } //!< \brief Destructor.

protected:
  void build(GA::EvaluationOp::Handle inEvalOp,
             Beagle::TerminationCheckOp::Handle inTermOp,
             IntegerVector inBitStringSize);

private:
  GenerationnalEvolver() { }

};

}
}

#endif // Beagle_GA_GenerationnalEvolver_hpp
