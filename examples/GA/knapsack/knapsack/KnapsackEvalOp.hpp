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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   KnapsackEvalOp.hpp
 *  \brief  Definition of the type KnapsackEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.2 $
 *  $Date: 2003/10/28 19:45:37 $
 */

/*!
 *  \defgroup Knapsack Multiobjective 0/1 Knapsack Example
 *  \brief Multiobjective 0/1 Knapsack (knapsack): Multiobjective GA example
 *
 *  \par Objective
 *  Find a combination of objects to put in a knapsack with a minimum weight but a maximum value.
 *
 *  \par Representation
 *  Bit strings made of 24 bits, where the ith bit designate whether the ith object is putted in the
 *  bag or not. The value and weight of each objects is randomly generated at each runs. 
 *
 *  \par Fitness
 *  First objective is the maximization of the knapsack's objects value. The second objective
 *  is the maximization of (maximum knapsack weight - objects weight), that is the minimization of
 *  the weight.
 *
 */
 
#ifndef KnapsackEvalOp_hpp
#define KnapsackEvalOp_hpp

#include <vector>
#include "beagle/Beagle.hpp"
#include "beagle/GA.hpp"


/*!
 *  \class KnapsackEvalOp KnapsackEvalOp.hpp "KnapsackEvalOp.hpp"
 *  \brief The individual evaluation class operator for the Knapsack problem.
 *  \ingroup Knapsack
 */
class KnapsackEvalOp : public Beagle::EvaluationOp {

public:

  //! KnapsackEvalOp allocator type.
  typedef Beagle::AllocatorT<KnapsackEvalOp,Beagle::EvaluationOp::Alloc>
          Alloc;
  //!< KnapsackEvalOp handle type.
  typedef Beagle::PointerT<KnapsackEvalOp,Beagle::EvaluationOp::Handle>
          Handle;
  //!< KnapsackEvalOp bag type.
  typedef Beagle::ContainerT<KnapsackEvalOp,Beagle::EvaluationOp::Bag>
          Bag;

  explicit KnapsackEvalOp(std::string inName="KnapsackEvalOp");

  virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
                                           Beagle::Context& ioContext);
  virtual void postInit(Beagle::System& ioSystem);

protected:
  std::vector< std::pair<float,float> > mObjects;
  float mMaxKnapsackWeight;

};

#endif // KnapsackEvalOp_hpp
