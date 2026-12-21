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
 *  \file   Beagle/Coev/EvaluationOp.cpp
 *  \brief  Source code of class Coev::EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Coev.hpp"

#include <algorithm>
#include <exception>
#include <string>
#include <vector>

using namespace Beagle;


/*!
 *  \brief Constructs an empty evaluation set with ID 0 and no context.
 */
Coev::EvaluationOp::EvalSet::EvalSet() :
	mID(0)
{ }


/*!
 *  \brief Constructs an evaluation set.
 *  \param inIndividuals Individuals of the set; the bag is copied, the individuals are shared.
 *  \param inContext Evolutionary context of the population that makes the set.
 *  \param inID ID of the evaluation set; the sets are given to evaluateSets sorted by ID.
 */
Coev::EvaluationOp::EvalSet::EvalSet(Individual::Bag& inIndividuals,
                                     Context::Handle  inContext,
                                     unsigned int     inID) :
	mIndividuals(inIndividuals),
	mContext(inContext),
	mID(inID)
{ }


/*!
 *  \brief Constructs a co-evolutionary evaluation operator.
 *  \param inName Name of the operator.
 *
 *  The trigger (number of sets that start an evaluation) is not an argument
 *  here: it is given to the Coev::Exchange added to the System.
 */
Coev::EvaluationOp::EvaluationOp(std::string inName) :
	Beagle::EvaluationOp(inName),
	mRoundThreads(0)
{ }


/*!
 *  \brief Returns the number of threads of a parallel evaluation of a round.
 *  \param ioSets Sets of the round (not modified).
 *  \return The sum of the thread counts of the distinct Systems of the sets'
 *    contexts (Beagle::OpenMP::getMaxNumThreads, omp_get_max_threads() for a
 *    System without an OpenMP component), at most omp_get_num_procs() and at
 *    least 1; 1 without OpenMP.
 *
 *  See the class description, Parallel evaluation.
 */
unsigned int Coev::EvaluationOp::countThreads(EvalSetVector& ioSets)
{
	Beagle_StackTraceBeginM();
	unsigned int lCount = 0;
#if defined(BEAGLE_HAVE_OPENMP)
	std::vector<const System*> lSystems;
	for(std::size_t i = 0; i < ioSets.size(); ++i) {
		if((ioSets[i].mContext == NULL) || (ioSets[i].mContext->getSystemHandle() == NULL)) continue;
		System& lSystem = ioSets[i].mContext->getSystem();
		if(std::find(lSystems.begin(), lSystems.end(), &lSystem) != lSystems.end()) continue;
		lSystems.push_back(&lSystem);
		OpenMP::Handle lOpenMP = castHandleT<OpenMP>(lSystem.haveComponent("OpenMP"));
		lCount += (lOpenMP != NULL) ? lOpenMP->getMaxNumThreads() : omp_get_max_threads();
	}
	const unsigned int lProcessors = omp_get_num_procs();
	if((lProcessors > 0) && (lCount > lProcessors)) lCount = lProcessors;
#else
	(void)ioSets;
#endif
	return (lCount == 0) ? 1 : lCount;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates the pending sets of the exchange: calls evaluateSets().
 *  \param ioSets Pending sets of the exchange, sorted by EvalSet::mID.
 *
 *  Called by Coev::Exchange::addSet, with the exchange locked, in place of a
 *  direct call of evaluateSets(), so that a derived operator can prepare the
 *  sets' contexts before the problem-specific evaluation and clean them up
 *  after it (Coev::GPEvaluationOp does). An override must call this method
 *  (which calls evaluateSets()) once and let its exceptions through. This
 *  method records the number of threads of the round, used by
 *  evaluateSetParallel() (see the class description, Parallel evaluation),
 *  calls evaluateSets(), and clears the count when it returns or throws.
 */
void Coev::EvaluationOp::evaluatePendingSets(EvalSetVector& ioSets)
{
	Beagle_StackTraceBeginM();
	mRoundThreads = countThreads(ioSets);
	try {
		evaluateSets(ioSets);
	} catch(...) {
		mRoundThreads = 0;
		throw;
	}
	mRoundThreads = 0;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates the individuals of a set in parallel, with the set's context as work context.
 *  \param ioSet Set whose individuals are evaluated; its context
 *    (EvalSet::mContext) is the work context and gets the evaluation counts.
 *  \param inEvaluate Function that evaluates one individual with a context of
 *    the calling thread.
 *  \throw Beagle::RunTimeException As the other overload.
 *
 *  Same as evaluateSetParallel(EvalSet&, Beagle::Context&, const EvaluateFunction&)
 *  with *ioSet.mContext as the work context.
 */
void Coev::EvaluationOp::evaluateSetParallel(EvalSet& ioSet, const EvaluateFunction& inEvaluate)
{
	Beagle_StackTraceBeginM();
	if(ioSet.mContext == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution evaluation operator '") + getName() +
		                               "': the evaluation set has no context!");
	}
	evaluateSetParallel(ioSet, *ioSet.mContext, inEvaluate);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates the individuals of a set in parallel under OpenMP and assigns their fitnesses.
 *  \param ioSet Set whose individuals are evaluated; each gets its fitness
 *    with assignFitness() and the set's context (EvalSet::mContext), which
 *    must not be NULL.
 *  \param ioWorkContext Context copied for each thread and given to \p
 *    inEvaluate; it must have a System. In an OMP NONE build, it is given as
 *    is.
 *  \param inEvaluate Function that evaluates one individual with a context of
 *    the calling thread and returns its fitness.
 *  \throw Beagle::RunTimeException If the set has no context, or the work
 *    context no System; any exception of \p inEvaluate is rethrown (the one of
 *    the lowest index).
 *
 *  Call it from evaluateSets(), once per set to evaluate in parallel; see the
 *  class description, Parallel evaluation, for the contract of \p inEvaluate
 *  and the number of threads. Under OpenMP, the work context is cloned once
 *  per thread with the Context allocator of its System's factory; when it is a
 *  Beagle::GP::Context, the primitive super set of its System (if any) gets
 *  one slot per thread, and each copy starts its own primitive table (see
 *  Beagle::GP::Context, Primitive table of an evaluation), ended after the
 *  loop. The loop (schedule static, or dynamic in DYNAMIC mode) stores the
 *  fitnesses; then assignFitness() is called in index order, in the calling
 *  thread, for every individual before the first one whose evaluation threw,
 *  so the evaluation counters equal those of the serial loop. Without OpenMP,
 *  the individuals are evaluated in index order with \p ioWorkContext and the
 *  loop stops at the first exception.
 *
 *  This loop is always a parallel region, never run serially by
 *  Beagle::ParallelLoop (`ec.omp.serial` does not apply): its team gathers the
 *  threads of all the populations of the round (Systems that evolve at the
 *  same time), and each of its iterations evaluates an individual against a
 *  whole set, which is long enough for the team to pay off.
 */
void Coev::EvaluationOp::evaluateSetParallel(EvalSet&                ioSet,
                                             Beagle::Context&        ioWorkContext,
                                             const EvaluateFunction& inEvaluate)
{
	Beagle_StackTraceBeginM();
	if(ioSet.mContext == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution evaluation operator '") + getName() +
		                               "': the evaluation set has no context!");
	}
	if(ioWorkContext.getSystemHandle() == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution evaluation operator '") + getName() +
		                               "': the work context of a parallel evaluation has no System!");
	}
	Individual::Bag&             lIndividuals = ioSet.mIndividuals;
	const int                    lSize = static_cast<int>(lIndividuals.size());
	std::vector<Fitness::Handle> lFitnesses(lSize);
	std::exception_ptr           lException;

#if defined(BEAGLE_HAVE_OPENMP)
	int          lExceptionIndex = lSize;
	unsigned int lNumThreads = mRoundThreads;
	if(lNumThreads == 0) {
		EvalSetVector lWork(1);
		lWork[0].mContext = &ioWorkContext;
		lNumThreads = countThreads(lWork);
	}
	System&      lSystem = ioWorkContext.getSystem();
	GP::Context* lGPContext = dynamic_cast<GP::Context*>(&ioWorkContext);
	if(lGPContext != NULL) {
		GP::PrimitiveSuperSet::Handle lSuperSet =
			castHandleT<GP::PrimitiveSuperSet>(lSystem.haveComponent("GP-PrimitiveSuperSet"));
		if(lSuperSet != NULL) lSuperSet->setNumberOfThreads(lNumThreads);
	}
	const Factory&         lFactory = lSystem.getFactory();
	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(lFactory.getAllocator(lFactory.getConceptTypeName("Context")));
	Context::Bag lContexts(lNumThreads);
	for(unsigned int i = 0; i < lNumThreads; ++i) {
		lContexts[i] = castHandleT<Context>(lContextAlloc->clone(ioWorkContext));
		lContexts[i]->setThreadIndex(i);
		if(lGPContext != NULL) castObjectT<GP::Context&>(*lContexts[i]).beginPrimitiveTable();
	}
	// An exception must not leave the parallel region: each iteration catches
	// it and the one of the lowest index is kept (see Beagle::EvaluationOp::operate).
#if defined(BEAGLE_USE_OMP_NR)
#pragma omp parallel for schedule(dynamic) num_threads(lNumThreads)
#else
#pragma omp parallel for schedule(static) num_threads(lNumThreads)
#endif
	for(int k = 0; k < lSize; ++k) {
		try {
			lFitnesses[k] = inEvaluate(*lIndividuals[k], *lContexts[ThreadIndex::current()]);
			if(lFitnesses[k].getPointer() == NULL) throwNullFitness(k);
		} catch(...) {
#pragma omp critical(Beagle_Coev_EvaluationOp_Exception)
			{
				if(k < lExceptionIndex) {
					lException = std::current_exception();
					lExceptionIndex = k;
				}
			}
		}
	}
	if(lGPContext != NULL) {
		for(unsigned int i = 0; i < lNumThreads; ++i) castObjectT<GP::Context&>(*lContexts[i]).endPrimitiveTable();
	}
	for(int k = 0; k < lExceptionIndex; ++k) assignFitness(lFitnesses[k], *lIndividuals[k], *ioSet.mContext);
#else
	// The serial loop of 4.0.0: each fitness is assigned before the next evaluation.
	for(int k = 0; k < lSize; ++k) {
		Fitness::Handle lFitness = inEvaluate(*lIndividuals[k], ioWorkContext);
		if(lFitness.getPointer() == NULL) throwNullFitness(k);
		assignFitness(lFitness, *lIndividuals[k], *ioSet.mContext);
	}
#endif
	if(lException) std::rethrow_exception(lException);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an evaluation set to the co-evolution exchange.
 *  \param inEvalSet Evaluation set to add (copied by the exchange).
 *  \param inBlocking If true, returns only once the set is evaluated. Otherwise
 *    returns at once, unless this set reaches the trigger, in which case this
 *    thread evaluates all the sets before returning.
 *  \throw Beagle::RunTimeException If the operator is not initialized (no
 *    exchange), or in the cases listed in Coev::Exchange::addSet.
 *
 *  Calls Coev::Exchange::addSet with this operator as the evaluator: if this
 *  set reaches the trigger, this operator's evaluateSets() is called.
 */
void Coev::EvaluationOp::addSet(EvalSet& inEvalSet, bool inBlocking)
{
	Beagle_StackTraceBeginM();
	if(mExchange == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution evaluation operator '") + getName() +
		                               "' has no Coev::Exchange: it must be initialized (init) first!");
	}
	mExchange->addSet(*this, inEvalSet, inBlocking);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the operator: fetches the Coev::Exchange of the System.
 *  \param ioSystem System of the population.
 *  \throw Beagle::RunTimeException If the System has no Coev::Exchange component, or if its
 *    population has more than one deme (see Coev::Exchange::checkOneDeme).
 *
 *  Calls Beagle::EvaluationOp::init, then Coev::Exchange::find and
 *  Coev::Exchange::checkOneDeme.
 */
void Coev::EvaluationOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::EvaluationOp::init(ioSystem);
	mExchange = Exchange::find(ioSystem, getName());
	Exchange::checkOneDeme(ioSystem, getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Gives a fitness to an individual and counts the evaluation.
 *  \param inFitness New fitness of the individual; it is marked valid.
 *  \param ioIndividual Individual whose fitness is set; it keeps the handle.
 *  \param ioContext Context of the individual's population (the EvalSet::mContext
 *    of its set); its four evaluation counters (processed and total, deme and
 *    vivarium) are incremented.
 *
 *  Use it in evaluateSets() for every fitness; see the class description.
 */
void Coev::EvaluationOp::assignFitness(Fitness::Handle inFitness,
                                       Individual&     ioIndividual,
                                       Context&        ioContext) const
{
	Beagle_StackTraceBeginM();
	ioIndividual.setFitness(inFitness);
	inFitness->setValid();
	ioContext.setProcessedDeme(ioContext.getProcessedDeme() + 1);
	ioContext.setTotalProcessedDeme(ioContext.getTotalProcessedDeme() + 1);
	ioContext.setProcessedVivarium(ioContext.getProcessedVivarium() + 1);
	ioContext.setTotalProcessedVivarium(ioContext.getTotalProcessedVivarium() + 1);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Breeds one individual with the child breeder and evaluates it through the exchange if needed.
 *  \param inBreedingPool Breeding pool, passed to the child breeder.
 *  \param inChild Node of this operator in the breeder tree; its first child is
 *    the breeder that produces the individual. Must not be NULL.
 *  \param ioContext Evolutionary context; its deme handle must be set.
 *  \return The bred individual.
 *
 *  On the first call of a generation (deme statistics missing or still valid),
 *  calls prepareStats(). When the bred individual's fitness is NULL or invalid,
 *  calls makeSets() with a bag holding that individual alone, then updates the
 *  deme and vivarium halls-of-fame with it (allocating them through the
 *  factory's `HallOfFame` concept when missing). The fitness is valid on
 *  return only if makeSets() ended with a blocking addSet(). Each call takes
 *  part in a round of the exchange, so the other populations must add the
 *  matching sets for each bred individual. An individual with a valid fitness
 *  is returned as is.
 */
Individual::Handle Coev::EvaluationOp::breed(Individual::Bag&           inBreedingPool,
                                             const BreederNode::Handle& inChild,
                                             Context&                   ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(inChild);

	Deme& lDeme = *ioContext.getDemeHandle();
	if((lDeme.getStats() == NULL) || lDeme.getStats()->isValid()) {
		prepareStats(lDeme, ioContext);
	}

	Beagle_NonNullPointerAssertM(inChild);
	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	Individual::Handle lBredIndividual =
		inChild->getBreederOp()->breed(inBreedingPool, inChild->getFirstChild(), ioContext);

	if((lBredIndividual->getFitness() == NULL) || (lBredIndividual->getFitness()->isValid() == false)) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Evaluating the fitness of a new bred individual");

		Individual::Bag lNonEvalIndiv;
		lNonEvalIndiv.push_back(lBredIndividual);
		Context::Handle lContext = &ioContext;
		makeSets(lNonEvalIndiv, lContext);

		Beagle_LogVerboseM(ioContext.getSystem().getLogger(), *lBredIndividual->getFitness());

		if(mDemeHOFSize->getWrappedValue() > 0) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Updating the deme hall-of-fame");
			HallOfFame::Handle lHoF = lDeme.getHallOfFame();
			if(lHoF == NULL) {
				const Factory&                  lFactory = ioContext.getSystem().getFactory();
				const HallOfFame::Alloc::Handle lHoFAlloc =
					castHandleT<HallOfFame::Alloc>(lFactory.getConceptAllocator("HallOfFame"));
				lHoF = castHandleT<HallOfFame>(lHoFAlloc->allocate());
				lDeme.addMember(lHoF);
			}
			lHoF->updateWithIndividual(mDemeHOFSize->getWrappedValue(), *lBredIndividual, ioContext);
		}
		if(mVivaHOFSize->getWrappedValue() > 0) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Updating the vivarium hall-of-fame");
			HallOfFame::Handle lHoF = ioContext.getVivarium().getHallOfFame();
			if(lHoF == NULL) {
				const Factory&                  lFactory = ioContext.getSystem().getFactory();
				const HallOfFame::Alloc::Handle lHoFAlloc =
					castHandleT<HallOfFame::Alloc>(lFactory.getConceptAllocator("HallOfFame"));
				lHoF = castHandleT<HallOfFame>(lHoFAlloc->allocate());
				ioContext.getVivarium().addMember(lHoF);
			}
			lHoF->updateWithIndividual(mVivaHOFSize->getWrappedValue(), *lBredIndividual, ioContext);
		}
	}

	return lBredIndividual;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Throws: a co-evolutionary operator does not evaluate individuals one at a time.
 *  \param inIndividual Unused.
 *  \param ioContext Unused.
 *  \return Never returns.
 *  \throw Beagle::InternalException Always; define makeSets() and evaluateSets() instead.
 */
Fitness::Handle Coev::EvaluationOp::evaluate(Individual&, Context&)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("evaluate", "Coev::EvaluationOp", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates the deme through the co-evolution exchange.
 *  \param ioDeme Deme to evaluate; passed whole to makeSets().
 *  \param ioContext Evolutionary context of the population.
 *
 *  Calls prepareStats(), then makeSets() with the deme, then updates the
 *  deme and vivarium halls-of-fame with the deme when `ec.hof.demesize` or
 *  `ec.hof.vivasize` is greater than 0 (allocating them through the factory's
 *  `HallOfFame` concept when missing). Unlike Beagle::EvaluationOp::operate,
 *  it neither skips individuals with a valid fitness (makeSets decides), nor
 *  traces the History, nor evaluates in parallel. See the class description.
 */
void Coev::EvaluationOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Evaluating the individuals fitness of the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme in co-evolution mode");

	prepareStats(ioDeme, ioContext);

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Calling co-evolution evaluation hook for the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");

	Context::Handle lContext = &ioContext;
	makeSets(ioDeme, lContext);

	if(mDemeHOFSize->getWrappedValue() > 0) {
		Beagle_LogDetailedM(
			ioContext.getSystem().getLogger(),
			"Updating the deme's hall-of-fame");
		HallOfFame::Handle lHoF = ioDeme.getHallOfFame();
		if(lHoF == NULL) {
			const Factory&                  lFactory = ioContext.getSystem().getFactory();
			const HallOfFame::Alloc::Handle lHoFAlloc =
				castHandleT<HallOfFame::Alloc>(lFactory.getConceptAllocator("HallOfFame"));
			lHoF = castHandleT<HallOfFame>(lHoFAlloc->allocate());
			ioDeme.addMember(lHoF);
		}
		lHoF->updateWithDeme(mDemeHOFSize->getWrappedValue(), ioDeme, ioContext);
		Beagle_LogVerboseM(ioContext.getSystem().getLogger(), *lHoF);
	}

	if(mVivaHOFSize->getWrappedValue() > 0) {
		Beagle_LogDetailedM(
			ioContext.getSystem().getLogger(),
			"Updating the vivarium's hall-of-fame");
		HallOfFame::Handle lHoF = ioContext.getVivarium().getHallOfFame();
		if(lHoF == NULL) {
			const Factory&                  lFactory = ioContext.getSystem().getFactory();
			const HallOfFame::Alloc::Handle lHoFAlloc =
				castHandleT<HallOfFame::Alloc>(lFactory.getConceptAllocator("HallOfFame"));
			lHoF = castHandleT<HallOfFame>(lHoFAlloc->allocate());
			ioContext.getVivarium().addMember(lHoF);
		}
		lHoF->updateWithDeme(mVivaHOFSize->getWrappedValue(), ioDeme, ioContext);
		Beagle_LogVerboseM(ioContext.getSystem().getLogger(), *lHoF);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether breed() can be called from several threads at once.
 *  \return False: each breed() takes part, in order, in a round of the exchange
 *    shared by the populations (makeSets()); a breeder tree that holds this
 *    operator is bred serially.
 */
bool Coev::EvaluationOp::isBreedParallelSafe() const
{
	return false;
}


/*!
 *  \brief Throws the exception of evaluateSetParallel() for an evaluation that returned NULL.
 *  \param inIndex Index of the individual in the set.
 *  \throw Beagle::RunTimeException Always.
 */
void Coev::EvaluationOp::throwNullFitness(int inIndex)
{
	throw Beagle_RunTimeExceptionM(std::string("The evaluation function of evaluateSetParallel() returned NULL for the ") +
	                               uint2ordinal(inIndex + 1) + " individual of the set.");
}
