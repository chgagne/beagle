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
 *  \file   AllZerosEvalOp.hpp
 *  \brief  Definition of the type AllZerosEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1 $
 *  $Date: 2003/05/24 19:30:16 $
 */

/*!
 *  \defgroup AllZeros All-Zeros Minimization Example
 *  \brief Function maximization (maxfct): A simple GA example with Open BEAGLE.
 *
 *  \par Objective
 *  Find a bit string filled with zeros.
 *
 *  \par Representation
 *  Bit strings made of N bits.
 *
 *  \par Fitness
 *  Number of ones in the bit string, where the perfect solution has a fitness of 0.
 *
 */
 
#ifndef AllZerosEvalOp_hpp
#define AllZerosEvalOp_hpp

#include <vector>
#include "beagle/Beagle.hpp"
#include "beagle/GA.hpp"


/*!
 *  \class AllZerosEvalOp AllZerosEvalOp.hpp "AllZerosEvalOp.hpp"
 *  \brief The individual evaluation class operator for the All-Zeros minimization problem.
 *  \ingroup AllZeros
 */
class AllZerosEvalOp : public Beagle::GA::EvaluationOp {

public:

  //! AllZerosEvalOp allocator type.
  typedef Beagle::AllocatorT<AllZerosEvalOp,Beagle::GA::EvaluationOp::Alloc>
          Alloc;
  //!< AllZerosEvalOp handle type.
  typedef Beagle::PointerT<AllZerosEvalOp,Beagle::GA::EvaluationOp::Handle>
          Handle;
  //!< AllZerosEvalOp bag type.
  typedef Beagle::ContainerT<AllZerosEvalOp,Beagle::GA::EvaluationOp::Bag>
          Bag;

  explicit AllZerosEvalOp(std::string inName="AllZerosEvalOp");

  virtual Beagle::Fitness::Handle evaluate(Beagle::GA::Individual& inIndividual,
                                           Beagle::Context& ioContext);

};

#endif // AllZerosEvalOp_hpp
