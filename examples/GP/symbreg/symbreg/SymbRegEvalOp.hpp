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
 *  \file   SymbRegEvalOp.hpp
 *  \brief  Definition of the type SymbRegEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2003/03/19 21:21:56 $
 */

#ifndef SymbRegEvalOp_hpp
#define SymbRegEvalOp_hpp

#include <string>
#include <vector>
#include "beagle/GP.hpp"


/*!
 *  The goal of the actual fitness measure is the value of the mean square error over 20 samples
 *  of the function to regress. The function is \f$f(x) = x^4 + x^3 + x^2 + x\f$, with \f$x\f$ in
 *  \f$[-1,1]\f$. The problem was first presented in pages 162-169 of "Genetic Programming I",
 *  John R. Koza, MIT Press, 1992.
 *  \brief The individual evaluation class operator for the problem of symbolic regression.
*/
class SymbRegEvalOp : public Beagle::GP::EvaluationOp {

public:

  //! SymbRegEvalOp allocator type.
  typedef Beagle::AllocatorT<SymbRegEvalOp,Beagle::GP::EvaluationOp::Alloc>
          Alloc;
  //!< SymbRegEvalOp handle type.
  typedef Beagle::PointerT<SymbRegEvalOp,Beagle::GP::EvaluationOp::Handle>
          Handle;
  //!< SymbRegEvalOp bag type.
  typedef Beagle::ContainerT<SymbRegEvalOp,Beagle::GP::EvaluationOp::Bag>
          Bag;

  explicit SymbRegEvalOp(std::string inName="SymbRegEvalOp");

  virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
                                           Beagle::GP::Context& ioContext);
  void sampleEquation(Beagle::System& ioSystem);
  
protected:
  std::vector<Beagle::Double> mX;
  std::vector<Beagle::Double> mY;

};

#endif // SymbRegEvalOp_hpp
