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
 *  \file   beagle/GP/EvolverGenerational.hpp
 *  \brief  Definition of the class GP::EvolverGenerational.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/04/16 20:17:55 $
 */

/*!
 *  \defgroup GPOp GP Operators and Evolvers
 *  \ingroup GPF
 *  \brief Genetic programming operators and evolvers, part of the GP framework.
 */
 
#ifndef Beagle_GP_EvolverGenerational_hpp
#define Beagle_GP_EvolverGenerational_hpp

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
 *  \class EvolverGenerational beagle/GP/EvolverGenerational.hpp "beagle/GP/EvolverGenerational.hpp"
 *  \brief Standard GP Generational evolver class.
 *  \ingroup GPF
 *  \ingroup GPOp
 */
class EvolverGenerational : public Beagle::Evolver {

public:

  //! GP::EvolverGenerational allocator type.
  typedef AllocatorT<EvolverGenerational,Beagle::Evolver::Alloc>
          Alloc;
  //! GP::EvolverGenerational handle type.
  typedef PointerT<EvolverGenerational,Beagle::Evolver::Handle>
          Handle;
  //! GP::EvolverGenerational bag type.
  typedef ContainerT<EvolverGenerational,Beagle::Evolver::Bag>
          Bag;

  explicit EvolverGenerational(Beagle::EvaluationOp::Handle inEvalOp);
  explicit EvolverGenerational(Beagle::EvaluationOp::Handle inEvalOp,
                               Beagle::TerminationOp::Handle inTermOp);
  virtual ~EvolverGenerational() { }

protected:
  void build(Beagle::EvaluationOp::Handle inEvalOp, Beagle::TerminationOp::Handle inTermOp);

private:
  EvolverGenerational() { }

};

}
}

#endif // Beagle_GP_EvolverGenerational_hpp
