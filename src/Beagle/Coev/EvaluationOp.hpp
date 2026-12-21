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
 *  \file   Beagle/Coev/EvaluationOp.hpp
 *  \brief  Definition of the class Coev::EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Coev::EvaluationOp, the abstract base of co-evolutionary
 *  evaluation operators, and its evaluation set, EvaluationOp::EvalSet.
 */

#ifndef Beagle_Coev_EvaluationOp_hpp
#define Beagle_Coev_EvaluationOp_hpp

#include <functional>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/EvaluationOp.hpp"


namespace Beagle
{
namespace Coev
{

class Exchange;

/*!
 *  \class EvaluationOp Beagle/Coev/EvaluationOp.hpp "Beagle/Coev/EvaluationOp.hpp"
 *  \brief Abstract co-evolutionary evaluation operator: evaluates individuals against those of other populations.
 *  \ingroup COEVF
 *  \ingroup Op
 *
 *  A co-evolutionary evaluation operator takes the place of the evaluation
 *  operator of each population of a co-evolution. Instead of evaluating
 *  individuals one at a time (evaluate() is private and throws), it groups
 *  them into evaluation sets that the Beagle::Coev::Exchange of the System
 *  collects from all the populations, and fitness is computed when the sets of
 *  every population are there. The user derives from it and defines two
 *  problem-specific methods:
 *  - makeSets(), called with the individuals to evaluate, builds the
 *    evaluation sets (struct EvalSet: individuals, their context and an ID)
 *    and gives each one to addSet();
 *  - evaluateSets(), called when the number of sets in the exchange reaches
 *    its trigger, with the sets of all the populations sorted by ID, computes
 *    the fitnesses and gives each one to its individual with assignFitness().
 *
 *  \par Algorithm
 *  operate() prepares the deme statistics counters (prepareStats(), see
 *  Beagle::EvaluationOp), calls makeSets() with the whole deme, then updates
 *  the deme and vivarium halls-of-fame with the deme. All the individuals of
 *  the deme are passed, whether their fitness is valid or not; makeSets
 *  decides what to evaluate. Used as a breeder (in a breeder tree), breed()
 *  breeds one individual with its child breeder and, if its fitness is NULL or
 *  invalid, calls makeSets() with a bag holding that individual alone, then
 *  updates the halls-of-fame with it.
 *
 *  \par
 *  The call to makeSets() must return only once the fitnesses are assigned,
 *  since the halls-of-fame and the following operators use them: the last
 *  addSet() of makeSets must be blocking (the default). Non-blocking calls
 *  before it let a population add several sets without waiting for each. The
 *  evaluation runs in the thread of the population that adds the last set,
 *  with the evaluateSets() of that population's operator, so every
 *  population's operator must be able to evaluate the sets of all the
 *  populations. Give each population distinct set IDs: evaluateSets() finds
 *  the sets by ID, and the sort makes their order, and seeded runs,
 *  independent of the order in which the threads add them.
 *
 *  \par
 *  assignFitness() sets the fitness, marks it valid and adds 1 to the four
 *  evaluation counters of the given context (deme and vivarium, generation and
 *  total), which the statistics and Beagle::EC::TermMaxEvalsOp read. Pass it
 *  the context of the individual's own set (EvalSet::mContext): a fitness
 *  assigned in another way leaves these counters short.
 *
 *  \par Register parameters
 *  Uses `ec.hof.vivasize` and `ec.hof.demesize`, registered by
 *  Beagle::EvaluationOp; the class registers none of its own.
 *
 *  \par Threading and life cycle
 *  init() runs when the evolver is initialized: it fetches the Exchange of
 *  the System (Beagle::Coev::Exchange::find) into mExchange and checks that
 *  `ec.pop.size` has a single entry. operate() runs in the population's own
 *  thread; evaluateSets() may run in another population's thread, with the
 *  exchange locked, while the threads that own the other sets wait in their
 *  blocking addSet(). evaluateSets() therefore writes the individuals and
 *  contexts of the other populations, and must use each set's own context.
 *  The operator does not evaluate in parallel under OpenMP unless
 *  evaluateSets() asks for it with evaluateSetParallel() (since 4.1.0; see
 *  Parallel evaluation below), and its isBreedParallelSafe() is false: a replacement strategy with it in its breeder
 *  tree breeds serially, since each breed() takes part, in order, in a round of
 *  the exchange shared by the populations (makeSets()).
 *
 *  \par Parallel evaluation
 *  evaluateSets() runs in one thread while the other populations wait. Since
 *  4.1.0, it can hand the individuals of one set to evaluateSetParallel(), a
 *  protected helper that evaluates them with a user function in an OpenMP
 *  loop and then assigns the fitnesses with assignFitness(), in index order.
 *  It is opt-in: an evaluateSets() that does not call it stays serial, since
 *  problem-specific code is not thread-safe in general. The function is called
 *  with one individual and a context of its own thread: a copy (clone) of the
 *  work context made for each thread, which is the set's context unless another
 *  one is given (for example the context of a GP population whose trees are
 *  run). The function must therefore only read the shared objects (the trees,
 *  the individuals of the other sets) and write nothing but per-thread state:
 *  the context it is given, the values of Beagle::GP::TokenT variables (one
 *  per thread, set with Beagle::Coev::GPEvaluationOp::setValue) and the value
 *  it returns; it must not call assignFitness(), addSet()
 *  or Coev::Exchange::broadcastTermination, and it must not draw from the
 *  System's randomizer: the loop runs more threads than one System has
 *  randomizers (`ec.omp.threads`), and the draws would depend on the thread
 *  count (Beagle::System::getRandomizer() throws for a thread without one).
 *  It must not return NULL (a Beagle::RunTimeException is then thrown for
 *  that individual). When the work context is a
 *  Beagle::GP::Context, the primitive super set of its System gets one slot per
 *  thread (Beagle::GP::PrimitiveSuperSet::setNumberOfThreads) before the loop,
 *  so that Beagle::Coev::GPEvaluationOp::setValue and the Beagle::GP::TokenT
 *  variables work per thread, and each copy holds its own primitive table.
 *
 *  \par
 *  Number of threads: during a round of the exchange, the sum of the
 *  `ec.omp.threads` values (Beagle::OpenMP::getMaxNumThreads) of the distinct
 *  Systems whose sets take part in the round, since their threads wait while
 *  this one evaluates; outside a round, the value of the work context's System.
 *  The count is at most omp_get_num_procs() and at least 1. It does not change
 *  the results: the fitness of an individual depends on the individual alone,
 *  so a run gives the same fitnesses with any number of threads, and in an
 *  OMP NONE build the helper is the serial loop of 4.0.0 (each fitness is
 *  assigned before the next evaluation). An exception thrown by the
 *  function is rethrown after the loop, the one of the lowest individual index;
 *  the individuals before it get their fitness, as in a serial loop.
 *
 *  \sa Beagle::Coev::Exchange, Beagle::Coev::GPEvaluationOp, the COEVF group page.
 */
class EvaluationOp : public Beagle::EvaluationOp
{

public:

	//! Coev::EvaluationOp allocator type.
	typedef AbstractAllocT<EvaluationOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! Coev::EvaluationOp handle type.
	typedef PointerT<EvaluationOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! Coev::EvaluationOp bag type.
	typedef ContainerT<EvaluationOp, Beagle::EvaluationOp::Bag>
		Bag;

	/*!
	 *  \struct EvalSet Beagle/Coev/EvaluationOp.hpp "Beagle/Coev/EvaluationOp.hpp"
	 *  \brief Evaluation set: individuals of one population, their context and an ID.
	 *
	 *  Made by makeSets() and given to addSet(). The exchange stores a copy, but
	 *  the copy shares the individuals and the context through their handles, so
	 *  evaluateSets() writes the fitnesses into the population's own individuals.
	 */
	struct EvalSet
	{
		Beagle::Individual::Bag mIndividuals;    //!< Individuals of the evaluation set (handles shared with the population).
		Beagle::Context::Handle mContext;        //!< Context of the population that made the set; pass it to assignFitness().
		unsigned int            mID;             //!< Set ID; the sets reach evaluateSets() sorted by ID.

		EvalSet();
		EvalSet(Beagle::Individual::Bag& inIndividuals,
		        Beagle::Context::Handle  inContext,
		        unsigned int             inID = 0);
	};

	//! Vector of evaluation sets, as given to evaluateSets().
	typedef std::vector<EvalSet> EvalSetVector;

	/*!
	 *  \brief Function that evaluates one individual, given to evaluateSetParallel().
	 *
	 *  Called with the individual and a context of the calling thread; returns
	 *  the new fitness (not NULL), which evaluateSetParallel() assigns.
	 */
	typedef std::function<Beagle::Fitness::Handle(Beagle::Individual&, Beagle::Context&)> EvaluateFunction;

	explicit EvaluationOp(std::string inName = "Coev-EvaluationOp");
	//! Destructor.
	virtual ~EvaluationOp()
	{ }

	/*!
	 *  \brief Evaluates the individuals of the evaluation sets of all the populations.
	 *  \param ioSets Pending sets of the exchange, as many as its trigger, sorted
	 *    by EvalSet::mID (stable sort). The individuals are modified.
	 *
	 *  Problem-specific. Called by Coev::Exchange::addSet with the exchange
	 *  locked, in the thread of the population that added the last set, so it
	 *  must handle the sets of every population. Assign each fitness with
	 *  assignFitness() and the set's own context (EvalSet::mContext), so that
	 *  the evaluation counters are right. It must not call addSet() (which
	 *  throws) nor Coev::Exchange::broadcastTermination. An exception thrown here
	 *  aborts the exchange; see Coev::Exchange.
	 */
	virtual void evaluateSets(EvalSetVector& ioSets) = 0;

	/*!
	 *  \brief Makes evaluation sets from individuals of the population and adds them to the exchange.
	 *  \param ioIndivBag Individuals to evaluate: the whole deme when called by
	 *    operate(), one bred individual when called by breed().
	 *  \param ioContext Evolutionary context of the population; store it in the
	 *    sets (EvalSet::mContext).
	 *
	 *  Problem-specific. Called by operate() once per generation in each
	 *  population, and by breed() once per bred individual whose fitness is
	 *  not valid. Builds one or more EvalSet with IDs distinct from those of the
	 *  other populations and gives each one to addSet(); the last call must be
	 *  blocking, so that the fitnesses are assigned when this method returns.
	 *  See the class description.
	 */
	virtual void makeSets(Beagle::Individual::Bag& ioIndivBag,
	                      Beagle::Context::Handle  ioContext) = 0;

	virtual void               addSet(EvalSet& inEvalSet, bool inBlocking = true);
	virtual void               assignFitness(Beagle::Fitness::Handle inFitness,
	                                         Beagle::Individual&     ioIndividual,
	                                         Beagle::Context&        ioContext) const;
	virtual Individual::Handle breed(Individual::Bag&           inBreedingPool,
	                                 const BreederNode::Handle& inChild,
	                                 Context&                   ioContext) override;
	virtual void               init(System& ioSystem) override;
	virtual bool               isBreedParallelSafe() const override;
	virtual void               operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override;

protected:

	friend class Beagle::Coev::Exchange;

	virtual void evaluatePendingSets(EvalSetVector& ioSets);
	void         evaluateSetParallel(EvalSet& ioSet, const EvaluateFunction& inEvaluate);
	void         evaluateSetParallel(EvalSet&                ioSet,
	                                 Beagle::Context&        ioWorkContext,
	                                 const EvaluateFunction& inEvaluate);

	//! Coev::Exchange of the System, set by init.
	PointerT<Exchange, Beagle::Component::Handle> mExchange;

private:

	static unsigned int      countThreads(EvalSetVector& ioSets);
	[[noreturn]] static void throwNullFitness(int inIndex);
	virtual Fitness::Handle  evaluate(Individual& inIndividual, Context& ioContext) override;

	unsigned int mRoundThreads; //!< Threads of the round being evaluated (evaluatePendingSets()), 0 outside a round.
};

}
}


#endif // Beagle_Coev_EvaluationOp_hpp
