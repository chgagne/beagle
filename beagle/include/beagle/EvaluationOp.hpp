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
 *  \file    EvaluationOp.hpp
 *  \brief   Definition of the class EvaluationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 15, 2002
 *
 *  $Id: EvaluationOp.hpp,v 1.5 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_EvaluationOp_hpp
#define Beagle_EvaluationOp_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/AbstractUnifBagT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Abstract evaluation operator class.
 */
class EvaluationOp : public Operator {

public:

  // Standard Beagle Object member types
  //! EvaluationOp allocator type.
  typedef AbstractAllocT<EvaluationOp,Operator::Alloc>
          Alloc;
  //! EvaluationOp handle type.
  typedef PointerT<EvaluationOp,Operator::Handle>
          Handle;
  //! EvaluationOp mixed bag type.
  typedef BagT<EvaluationOp,Operator::MixedBag>
          MixedBag;
  //! EvaluationOp uniform bag type.
  typedef AbstractUnifBagT<EvaluationOp,Operator::UnifBag>
          UnifBag;

  explicit EvaluationOp(std::string inName=std::string("EvaluationOp"));
  virtual ~EvaluationOp() { }  //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

  /*!
   *  \brief Evaluate the fitness of the given individual.
   *  \param inIndividual Current individual to evaluate.
   *  \param ioContext Evolutionary context.
   *  \return Handle to the fitness value of the individual.
   */
  virtual Fitness::Handle evaluate(Individual& inIndividual, Context& ioContext) = 0;

protected:
  UInt::Handle mHOFSize;

};

}

#endif // Beagle_EvaluationOp_hpp
