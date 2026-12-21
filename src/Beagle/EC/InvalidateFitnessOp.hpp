/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/EC/InvalidateFitnessOp.hpp
 *  \brief  Definition of the class InvalidateFitnessOp.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::InvalidateFitnessOp, which marks fitnesses as invalid so
 *  that the individuals are evaluated again.
 */

#ifndef Beagle_EC_InvalidateFitnessOp_hpp
#define Beagle_EC_InvalidateFitnessOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class InvalidateFitnessOp Beagle/EC/InvalidateFitnessOp.hpp "Beagle/EC/InvalidateFitnessOp.hpp"
 *  \brief Marks the fitness of individuals as invalid, so that they are evaluated again.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  Evaluation operators evaluate only the individuals whose fitness is invalid.
 *  InvalidateFitnessOp forces a new evaluation, for example when the fitness
 *  function changes during the run (a new training set, a moving target) or
 *  after an operator that modifies individuals without invalidating them. It
 *  works in two ways:
 *  - as a **standard operator**, operate() invalidates the fitness of every
 *    individual of the deme that has one;
 *  - as a **breeder**, it passes through: breed() calls its single child in the
 *    breeder tree, invalidates the fitness of the individual returned (if valid)
 *    and returns it, and getBreedingProba() returns the child's probability.
 *
 *  It registers no parameter. Its breed() keeps no state, so it can be called
 *  from several threads at once (isBreedParallelSafe() is true).
 *
 *  \par XML
 *  The element has no attribute. As a standard operator:
 *  <tt>\<InvalidateFitnessOp/\></tt>. As a breeder, it wraps one child, for
 *  example in front of an evaluation operator:
 *  \code{.xml}
 *  <MyEvalOp>
 *    <InvalidateFitnessOp>
 *      <SelectTournamentOp/>
 *    </InvalidateFitnessOp>
 *  </MyEvalOp>
 *  \endcode
 *
 *  \sa Beagle::Fitness::setInvalid(), Beagle::EvaluationOp
 */
class InvalidateFitnessOp : public Beagle::BreederOp
{

public:

	//! InvalidateFitnessOp allocator type.
	typedef Beagle::AllocatorT<InvalidateFitnessOp, Beagle::BreederOp::Alloc> Alloc;
	//! InvalidateFitnessOp handle type.
	typedef Beagle::PointerT<InvalidateFitnessOp, Beagle::BreederOp::Handle> Handle;
	//! InvalidateFitnessOp bag type.
	typedef Beagle::ContainerT<InvalidateFitnessOp, Beagle::BreederOp::Bag> Bag;

	explicit InvalidateFitnessOp(std::string inName = "InvalidateFitnessOp");
	//! Destructor.
	virtual ~InvalidateFitnessOp()
	{ }

	virtual Beagle::Individual::Handle breed(Beagle::Individual::Bag&           inBreedingPool,
	                                         const Beagle::BreederNode::Handle& inChild,
	                                         Beagle::Context&                   ioContext) override;
	virtual double                     getBreedingProba(const Beagle::BreederNode::Handle& inChild) override;
	virtual bool                       isBreedParallelSafe() const override;
	virtual void                       operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override;
};

}

}

#endif // Beagle_EC_InvalidateFitnessOp_hpp
