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
 *  \file   Beagle/Core/EvaluationOp.hpp
 *  \brief  Definition of the class EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EvaluationOp, the abstract base of the operators that
 *  compute the fitness of individuals.
 */

#ifndef Beagle_Core_EvaluationOp_hpp
#define Beagle_Core_EvaluationOp_hpp

#include <string>
#include <iostream>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Context.hpp"
#include "Beagle/Core/Logger.hpp"
#include "Beagle/Core/BreederOp.hpp"
#include "Beagle/Core/Double.hpp"

namespace Beagle
{

/*!
 *  \class EvaluationOp Beagle/Core/EvaluationOp.hpp "Beagle/Core/EvaluationOp.hpp"
 *  \brief Abstract base of the fitness evaluation operators.
 *  \ingroup Core
 *  \ingroup Op
 *  \ingroup FitStats
 *
 *  A problem defines its fitness function by deriving from EvaluationOp (or
 *  from a representation-specific subclass such as Beagle::GP::EvaluationOp)
 *  and implementing evaluate(), which receives one individual and returns a new
 *  fitness object. Everything else is done here: deciding which individuals need
 *  an evaluation, marking their fitness valid, counting the evaluations,
 *  updating the halls-of-fame and tracing the evaluation in the History, when
 *  the System has one. The program usually registers the operator with
 *  Beagle::System::setEvaluationOp(), which also makes it the factory's
 *  `EvaluationOp` concept.
 *
 *  The operator is used in two ways:
 *  - as a **standard operator** (in the bootstrap or main-loop set of a
 *    generational evolver), operate() evaluates every individual of the deme
 *    whose fitness is missing (NULL) or invalid; the others keep their fitness;
 *  - as a **breeder** (in a breeder tree, for example under
 *    Beagle::EC::SteadyStateOp), breed() asks its single child for one
 *    individual and evaluates it if its fitness is missing or invalid, so that
 *    each individual bred is evaluated before it enters the deme:
 *  \code{.xml}
 *  <SteadyStateOp>
 *    <MaxFctEvalOp>
 *      <BitStr-CrossoverOnePointOp>
 *        <SelectTournamentOp/>
 *        <SelectTournamentOp/>
 *      </BitStr-CrossoverOnePointOp>
 *    </MaxFctEvalOp>
 *    ...
 *  </SteadyStateOp>
 *  \endcode
 *  As a breeder it has no breeding probability of its own: getBreedingProba()
 *  returns its child's.
 *
 *  \par Counting evaluations
 *  The context holds four counters: evaluations of the current generation and
 *  since the start of the run, for the current deme and for the vivarium. The
 *  statistics operators copy them into the `processed` and `total-processed`
 *  items of the deme and vivarium statistics, and termination on a number of
 *  evaluations reads them. Before the first evaluation of a generation,
 *  prepareStats() resets the generation counters and reloads the totals from the
 *  statistics of the previous generation; several evaluation operators in the
 *  same generation add to the same counts (details in prepareStats()).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.hof.vivasize` | UInt | 1 | Size of the vivarium's hall-of-fame; 0 keeps none. |
 *  | `ec.hof.demesize` | UInt | 0 | Size of each deme's hall-of-fame; 0 keeps none. |
 *  A hall-of-fame holds copies of the best individuals seen so far and does not
 *  take part in the evolution. Also uses the parameters of Beagle::BreederOp.
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized.
 *  operate() runs once per deme, with the context's deme set. Under OpenMP
 *  (`BEAGLE_OMP_MODE` STATIC or DYNAMIC), operate() evaluates the individuals
 *  of the deme in parallel, each thread with its own copy of the context (made
 *  by cloning the caller's context), so evaluate() must be safe to call from
 *  several threads at once on different individuals; Beagle::System::getRandomizer()
 *  gives each thread its own randomizer. operate() first lists the individuals
 *  to evaluate (NULL or invalid fitness), in index order; STATIC gives each
 *  thread one contiguous block of that list, the blocks differing in size by at
 *  most one, which shares the evaluations evenly and keeps a run reproducible
 *  for a given seed and thread count; DYNAMIC hands individuals to threads as
 *  they become free. History tracing is serialized; counters and
 *  halls-of-fame are updated after the parallel loop. breed() runs in the
 *  calling thread; a replacement strategy that breeds in parallel
 *  (Beagle::ReplacementStrategyOp::breedOffspring()) calls it from several
 *  threads at once, which isBreedParallelSafe() allows (true): evaluate() is then
 *  called concurrently, as by operate(), and the hall-of-fame updates are
 *  deferred to the end of the loop. A subclass whose breed() or evaluate()
 *  keeps state shared between calls must override isBreedParallelSafe() to
 *  return false (Beagle::Coev::EvaluationOp does).
 *
 *  \sa Beagle::Fitness, Beagle::HallOfFame, Beagle::Stats,
 *      Beagle::EC::EvaluationMultipleOp, Beagle::GP::EvaluationOp
 */
class EvaluationOp : public BreederOp
{

public:

	//! EvaluationOp allocator type.
	typedef AbstractAllocT<EvaluationOp, BreederOp::Alloc>
		Alloc;
	//! EvaluationOp handle type.
	typedef PointerT<EvaluationOp, BreederOp::Handle>
		Handle;
	//! EvaluationOp bag type.
	typedef ContainerT<EvaluationOp, BreederOp::Bag>
		Bag;

	explicit EvaluationOp(std::string inName = "EvaluationOp");
	//! Destructor.
	virtual ~EvaluationOp()
	{ }

	/*!
	 *  \brief Computes the fitness of an individual; implemented by each problem.
	 *  \param inIndividual Individual to evaluate.
	 *  \param ioContext Evolutionary context; its individual handle and index
	 *    are set to \p inIndividual when called from operate(). Under OpenMP it
	 *    is the calling thread's copy of the context.
	 *  \return Handle to a fitness object for the individual. The caller stores
	 *    it in the individual and marks it valid; the method does not have to.
	 */
	virtual Fitness::Handle evaluate(Individual& inIndividual, Context& ioContext) = 0;

	virtual Individual::Handle breed(Individual::Bag&           inBreedingPool,
	                                 const BreederNode::Handle& inChild,
	                                 Context&                   ioContext) override;
	virtual double             getBreedingProba(BreederNode::Handle inChild) override;
	virtual void               registerParams(System& ioSystem) override;
	virtual void               operate(Deme& ioDeme, Context& ioContext) override;
	virtual Fitness::Handle    test(Individual::Handle inIndividual, System::Handle ioSystem);
	virtual bool               isBreedParallelSafe() const override;
	virtual void               prepareParallelBreeding(unsigned int inNumThreads, Context& ioContext) override;

protected:

	virtual void prepareStats(Deme& ioDeme, Context& ioContext);
	virtual void updateHallOfFameWithDeme(Deme& ioDeme, Context& ioContext);
	virtual void updateHallOfFameWithIndividual(Individual& ioIndividual, Context& ioContext);
	virtual void updateStats(unsigned int inNumProcessed, Context& ioContext);

	UInt::Handle mVivaHOFSize;  //!< Size of the vivarium's hall-of-fame (`ec.hof.vivasize`).
	UInt::Handle mDemeHOFSize;  //!< Size of each deme's hall-of-fame (`ec.hof.demesize`).

	// Applies the hall-of-fame updates deferred during a parallel breeding.
	friend class ReplacementStrategyOp;
};

}

#endif // Beagle_Core_EvaluationOp_hpp
