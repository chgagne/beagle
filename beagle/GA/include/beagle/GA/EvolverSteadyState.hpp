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
 *  \file   beagle/GA/EvolverSteadyState.hpp
 *  \brief  Definition of the class GA::EvolverSteadyState.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.10 $
 *  $Date: 2003/04/16 20:17:55 $
 */

#ifndef Beagle_GA_EvolverSteadyState_hpp
#define Beagle_GA_EvolverSteadyState_hpp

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
#include "beagle/GA/EvaluationOp.hpp"
#include "beagle/TerminationOp.hpp"
#include "beagle/SteadyStateOp.hpp"
#include "beagle/IntegerVector.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \class EvolverSteadyState beagle/GA/EvolverSteadyState.hpp "beagle/GA/EvolverSteadyState.hpp"
 *  \brief Standard GA Generational evolver class.
 *  \ingroup GAF
 *  \ingroup GAOp
 */
class EvolverSteadyState : public Beagle::Evolver {

public:

  //! GA::EvolverSteadyState allocator type.
  typedef AllocatorT<EvolverSteadyState,Beagle::Evolver::Alloc>
          Alloc;
  //! GA::EvolverSteadyState handle type.
  typedef PointerT<EvolverSteadyState,Beagle::Evolver::Handle>
          Handle;
  //! GA::EvolverSteadyState bag type.
  typedef ContainerT<EvolverSteadyState,Beagle::Evolver::Bag>
          Bag;

  explicit EvolverSteadyState(Beagle::EvaluationOp::Handle inEvalOp,
                              const IntegerVector& inBitStringSize);
  explicit EvolverSteadyState(Beagle::EvaluationOp::Handle inEvalOp,
                              Beagle::TerminationOp::Handle inTermOp,
                              const IntegerVector& inBitStringSize);
  virtual ~EvolverSteadyState() { }

  virtual void initialize(System::Handle ioSystem, int& ioArgc, char** ioArgv);
  
protected:
  void build(Beagle::EvaluationOp::Handle  inEvalOp,
             Beagle::TerminationOp::Handle inTermOp,
             const IntegerVector& inBitStringSize);

private:
  EvolverSteadyState() { }

};

}
}

#endif // Beagle_GA_EvolverSteadyState_hpp
