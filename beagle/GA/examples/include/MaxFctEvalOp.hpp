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
 *  \file    MaxFctEvalOp.hpp
 *  \brief   Definition of the type MaxFctEvalOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 26, 2002
 *
 *  $Id: MaxFctEvalOp.hpp,v 1.2 2002/03/21 21:00:28 cgagne Exp cgagne $
 */

#ifndef MaxFctEvalOp_hpp
#define MaxFctEvalOp_hpp

#include <vector>
#include "beagle/GA.hpp"


/*!
 *  The goal of the actual fitness measure is the value of the function
 *  f(x1,x2) = 21.5 + x1 sin(4pi x1) + x2 sin(20pi x2) with x1 in [-3,12.1] and x2 in [4.1,5.8].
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
  //!< MaxFctEvalOp mixed bag type.
  typedef Beagle::BagT<MaxFctEvalOp,Beagle::GA::EvaluationOp::MixedBag>
          MixedBag;
  //!< MaxFctEvalOp uniform bag type.
  typedef Beagle::UniformBagT<MaxFctEvalOp,Beagle::GA::EvaluationOp::UnifBag>
          UnifBag;


  explicit MaxFctEvalOp(std::vector<unsigned int> inEncoding,
                        std::string inName=std::string("MaxFctEvalOp"));

  virtual Beagle::Fitness::Handle evaluateGA(Beagle::GA::Individual& inIndividual,
                                             Beagle::Context& ioContext);

protected:
  std::vector<Beagle::GA::BitString::DecodingKey> mDecodingKeys; //!< Decoding keys.

};

#endif // MaxFctEvalOp_hpp
