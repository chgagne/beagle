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
 *  \file    beagle/GP/GenerationalEvolver.hpp
 *  \brief   Definition of the class GP::GenerationalEvolver.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 16:47:48 $
 */

#ifndef Beagle_GP_GenerationalEvolver_hpp
#define Beagle_GP_GenerationalEvolver_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/Evolver.hpp"
#include "beagle/GP/EvaluationOp.hpp"
#include "beagle/TerminationOp.hpp"
#include "beagle/IntegerVector.hpp"

namespace Beagle {
namespace GP {

/*!
 *  \brief Standard GP Generational evolver class.
 */
class GenerationalEvolver : public Beagle::Evolver {

public:

  // Standard Beagle Object member types
  //! GP::GenerationalEvolver allocator type.
  typedef AllocatorT<GenerationalEvolver,Beagle::Evolver::Alloc>
          Alloc;
  //! GP::GenerationalEvolver handle type.
  typedef PointerT<GenerationalEvolver,Beagle::Evolver::Handle>
          Handle;
  //! GP::GenerationalEvolver bag type.
  typedef ContainerT<GenerationalEvolver,Beagle::Evolver::Bag>
          Bag;

  explicit GenerationalEvolver(Beagle::EvaluationOp::Handle inEvalOp);
  explicit GenerationalEvolver(Beagle::EvaluationOp::Handle inEvalOp,
                               Beagle::TerminationOp::Handle inTermOp);
  virtual ~GenerationalEvolver() { }

protected:
  void build(Beagle::EvaluationOp::Handle inEvalOp,
             Beagle::TerminationOp::Handle inTermOp);

private:
  GenerationalEvolver() { }

};

}
}

#endif // Beagle_GP_GenerationalEvolver_hpp
