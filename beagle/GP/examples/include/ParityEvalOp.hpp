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
 *  \file    ParityEvalOp.hpp
 *  \brief   Definition of the type ParityEvalOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 16:47:45 $
 */

#ifndef ParityEvalOp_hpp
#define ParityEvalOp_hpp

#include <string>
#include <vector>
#include "beagle/GP.hpp"


/*!
 *  The goal of the actual fitness measure is the rate of good prediction for the boolean parity-6
 *  problem.
 *  \brief The individual evaluation class operator for the parity-6 problem.
 */
class ParityEvalOp : public Beagle::GP::EvaluationOp {

public:

  // Nested standard Beagle Object types
  //! ParityEvalOp allocator type.
  typedef Beagle::AllocatorT<ParityEvalOp,Beagle::GP::EvaluationOp::Alloc>
          Alloc;
  //!< ParityEvalOp handle type.
  typedef Beagle::PointerT<ParityEvalOp,Beagle::GP::EvaluationOp::Handle>
          Handle;
  //!< ParityEvalOp bag type.
  typedef Beagle::ContainerT<ParityEvalOp,Beagle::GP::EvaluationOp::Bag>
          Bag;

  explicit ParityEvalOp(std::string inName=std::string("ParityEvalOp"));

  virtual void initialize(Beagle::System& ioSystem);
  virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
                                           Beagle::GP::Context& ioContext);

protected:
  std::vector< std::vector<Beagle::Bool> > mInputs;
  std::vector<Beagle::Bool>                mOutputs;

};

#endif // ParityEvalOp_hpp
