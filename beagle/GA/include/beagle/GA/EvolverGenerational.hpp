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
 *  \file   beagle/GA/EvolverGenerational.hpp
 *  \brief  Definition of the class GA::EvolverGenerational.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/04/16 20:17:55 $
 */

/*!
 *  \defgroup GAOp GA Operators and Evolvers
 *  \ingroup GAF
 *  \brief Genetic algorithms operators and evolvers, part of the GA framework.
 */
 
#ifndef Beagle_GA_EvolverGenerational_hpp
#define Beagle_GA_EvolverGenerational_hpp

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
#include "beagle/IntegerVector.hpp"

namespace Beagle {
namespace GA {

/*!
 *  \class EvolverGenerational beagle/GA/EvolverGenerational.hpp "beagle/GA/EvolverGenerational.hpp"
 *  \brief Standard GA Generational evolver class.
 *  \ingroup GAF
 *  \ingroup GAOp
 */
class EvolverGenerational : public Beagle::Evolver {

public:

  //! GA::EvolverGenerational allocator type.
  typedef AllocatorT<EvolverGenerational,Beagle::Evolver::Alloc>
          Alloc;
  //! GA::EvolverGenerational handle type.
  typedef PointerT<EvolverGenerational,Beagle::Evolver::Handle>
          Handle;
  //! GA::EvolverGenerational bag type.
  typedef ContainerT<EvolverGenerational,Beagle::Evolver::Bag>
          Bag;

  explicit EvolverGenerational(Beagle::EvaluationOp::Handle inEvalOp,
                               const IntegerVector& inBitStringSize);
  explicit EvolverGenerational(Beagle::EvaluationOp::Handle inEvalOp,
                               Beagle::TerminationOp::Handle inTermOp,
                               const IntegerVector& inBitStringSize);
  virtual ~EvolverGenerational() { }

protected:
  void build(Beagle::EvaluationOp::Handle inEvalOp,
             Beagle::TerminationOp::Handle inTermOp,
             const IntegerVector& inBitStringSize);

private:
  EvolverGenerational() { }  //!< Prohibited constructor!

};

}
}

#endif // Beagle_GA_EvolverGenerational_hpp
