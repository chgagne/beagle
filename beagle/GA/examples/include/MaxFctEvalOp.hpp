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
 *  \file    MaxFctEvalOp.hpp
 *  \brief   Definition of the type MaxFctEvalOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 16:47:42 $
 */

#ifndef MaxFctEvalOp_hpp
#define MaxFctEvalOp_hpp

#include <vector>
#include "beagle/GA.hpp"


/*!
 *  The goal of the actual fitness measure is the value of the function
 *  $f(x) = \frac{161.8}{(u_N^2 \sum_{k=0}^{N-1}(x_k^2 + u_k^2))}$ with
 *  $x = <x_0, x_1, ..., x_{N-1}>$, $u_{k+1} = x_k + u_k$, $x_k$ in $[-200,200]$ for all $k$,
 *  $N = 5$ and $u_0 = 10$.
 *  \brief The individual evaluation class operator for the problem of function maximisation.
 */
class MaxFctEvalOp : public Beagle::GA::EvaluationOp {

public:

  // Nested standard Beagle Object types
  //! MaxFctEvalOp allocator type.
  typedef Beagle::AllocatorT<MaxFctEvalOp,Beagle::GA::EvaluationOp::Alloc>
          Alloc;
  //!< MaxFctEvalOp handle type.
  typedef Beagle::PointerT<MaxFctEvalOp,Beagle::GA::EvaluationOp::Handle>
          Handle;
  //!< MaxFctEvalOp bag type.
  typedef Beagle::ContainerT<MaxFctEvalOp,Beagle::GA::EvaluationOp::Bag>
          Bag;


  explicit MaxFctEvalOp(std::vector<unsigned int> inEncoding,
                        std::string inName=std::string("MaxFctEvalOp"));

  virtual Beagle::Fitness::Handle evaluate(Beagle::GA::Individual& inIndividual,
                                           Beagle::Context& ioContext);

protected:
  std::vector<Beagle::GA::BitString::DecodingKey> mDecodingKeys; //!< Decoding keys.

};

#endif // MaxFctEvalOp_hpp
