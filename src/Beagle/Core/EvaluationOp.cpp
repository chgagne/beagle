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
 *  \file   Beagle/Core/EvaluationOp.cpp
 *  \brief  Source code of class EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"
#include <algorithm>
#include <exception>
#include <string>
#include <typeinfo>
#include <vector>
#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif //BEAGLE_HAVE_OPENMP


using namespace Beagle;


namespace
{

/*!
 *  \brief Finds the worst entry of a hall-of-fame that the filter of a parallel
 *    breeding can rely on.
 *  \param inHoF Hall-of-fame updated by the breeding (may be NULL).
 *  \param inSize Its target number of entries.
 *  \param outWorst Set to a worst entry when the function returns true.
 *  \return True if \p inHoF is of the exact type Beagle::HallOfFame and holds
 *    exactly \p inSize entries, none NULL; false otherwise (the filter must then
 *    stay off). Any minimal entry does, Individual::isLess() being a strict
 *    weak order.
 */
bool findFullHallOfFameWorst(const HallOfFame::Handle& inHoF, unsigned int inSize, const Individual*& outWorst)
{
	if(inHoF == NULL) return false;
	const HallOfFame& lHoF = *inHoF;
	if(typeid(lHoF) != typeid(HallOfFame)) return false;
	if(lHoF.size() != inSize) return false;
	const Individual* lWorst = NULL;
	for(unsigned int i = 0; i < lHoF.size(); ++i) {
		const Individual* lEntry = lHoF[i].mIndividual.getPointer();
		if(lEntry == NULL) return false;
		if((lWorst == NULL) || lEntry->isLess(*lWorst)) lWorst = lEntry;
	}
	outWorst = lWorst;
	return true;
}

/*!
 *  \brief Copies a new fitness value into an individual's fitness, when it can.
 *  \param ioOld Fitness of the individual (may be NULL).
 *  \param inNew Fitness returned by the evaluation (may be NULL).
 *  \param ioSystem Evolutionary system.
 *  \return True if \p ioOld was overwritten: it is held by its individual only,
 *    allows copies in place (Beagle::Member::canCopyInPlace()) and is of the
 *    exact type of \p inNew. False otherwise, nothing done.
 */
bool copyFitnessInPlace(Fitness* ioOld, const Fitness::Handle& inNew, System& ioSystem)
{
	if((ioOld == NULL) || (inNew == NULL) || (ioOld->getRefCounter() != 1) || (ioOld->canCopyInPlace() == false)) return false;
	const Fitness& lNew = *inNew;
	if(typeid(*ioOld) != typeid(lNew)) return false;
	ioOld->copy(lNew, ioSystem);
	return true;
}

} // namespace


/*!
 *  \brief Constructs an evaluation operator.
 *  \param inName Name of the operator, used as its XML tag.
 */
EvaluationOp::EvaluationOp(std::string inName) :
	BreederOp(inName)
{ }


/*!
 *  \brief Breeds one individual with the child breeder and evaluates it if needed.
 *  \param inBreedingPool Breeding pool, passed to the child breeder.
 *  \param inChild Node of this operator in the breeder tree; its first child is
 *    the breeder that produces the individual. Must not be NULL.
 *  \param ioContext Evolutionary context; its deme handle must be set.
 *  \return The bred individual, with a valid fitness.
 *
 *  On the first call of a generation (deme statistics missing or still valid),
 *  calls prepareStats(). When the bred individual's fitness is NULL or invalid,
 *  evaluates it with evaluate(), marks the fitness valid, gives the individual a
 *  History ID and traces the evaluation if the System has a History, adds 1 to
 *  the four evaluation counters of the context and updates the halls-of-fame
 *  with the individual. An individual with a valid fitness (for example a plain
 *  reproduction) is returned as is.
 *
 *  In a parallel breeding (Beagle::BreederOp::isBreedingInParallel(), see
 *  Beagle::ReplacementStrategyOp::breedOffspring()), the statistics were
 *  prepared before the loop, and the hall-of-fame update is deferred: the
 *  individual is recorded with the index of the offspring being bred, and the
 *  replacement strategy calls updateHallOfFameWithIndividual() after the loop.
 *  When this operator is the top-level node of the alternative, the individual
 *  is the offspring itself, which nothing changes before the update; deeper in
 *  the tree, an operator above it may still change it, so a copy is recorded.
 *
 *  In a breeding loop that recycles individuals (see "Recycled individuals" in
 *  Beagle::ReplacementStrategyOp), the fitness returned by evaluate() is copied
 *  into the individual's fitness when that one is held by the individual only,
 *  allows it (Beagle::Member::canCopyInPlace()) and has the same exact type;
 *  the individual then keeps its fitness object, with the new value. Freeing
 *  in a breeding thread the fitness that another thread allocated, generation
 *  after generation, made the macOS small-object allocator hold ever more
 *  memory (a (mu,lambda) ES at 6 threads grew by about 100 MiB per 1000
 *  generations).
 */
Individual::Handle EvaluationOp::breed(Individual::Bag&           inBreedingPool,
                                       const BreederNode::Handle& inChild,
                                       Context&                   ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(inChild);

	// The deme and its statistics are shared by all breeding threads: they are
	// read through references, so that their reference counts are not written.
	Deme&                lDeme = ioContext.getDeme();
	const Stats::Handle& lStats = static_cast<const Deme&>(lDeme).getStats();
	if((lStats == NULL) || lStats->isValid()) {
		prepareStats(lDeme, ioContext);
	}

	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	Individual::Handle lBredIndividual =
		inChild->getBreederOp()->breed(inBreedingPool, inChild->getFirstChild(), ioContext);

	if((lBredIndividual->getFitness() == NULL) || (lBredIndividual->getFitness()->isValid() == false)) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Evaluating the fitness of a new bred individual");

		// In a loop that recycles individuals, the new value is copied into the
		// individual's fitness when it can be, rather than replacing it: the
		// individual may have been allocated by another breeding thread, and
		// freeing its fitness here, generation after generation, makes the
		// macOS small-object allocator hold more and more memory.
		Fitness::Handle   lFitness = evaluate(*lBredIndividual, ioContext);
		const BreedState* lLoopState = getBreedState();
		Fitness* const    lOldFitness = lBredIndividual->getFitness().getPointer();
		if((lLoopState == NULL) || (lLoopState->mSpares == NULL) ||
		   (copyFitnessInPlace(lOldFitness, lFitness, ioContext.getSystem()) == false)) {
			lBredIndividual->setFitness(lFitness);
		}
		lBredIndividual->getFitness()->setValid();
		BreedState* lParallelState = getParallelBreedState();
		if(lParallelState == NULL) {
			History* lHistory = getBreedHistory(ioContext.getSystem());
			if(lHistory != NULL) {
				lHistory->allocateID(*lBredIndividual);
				lHistory->trace(ioContext, std::vector<HistoryID>(), lBredIndividual, getName(), "evaluation");
			}
		}

		ioContext.setProcessedDeme(ioContext.getProcessedDeme() + 1);
		ioContext.setTotalProcessedDeme(ioContext.getTotalProcessedDeme() + 1);
		ioContext.setProcessedVivarium(ioContext.getProcessedVivarium() + 1);
		ioContext.setTotalProcessedVivarium(ioContext.getTotalProcessedVivarium() + 1);

		Beagle_LogVerboseM(ioContext.getSystem().getLogger(), *lBredIndividual->getFitness());

		if(lParallelState == NULL) {
			updateHallOfFameWithIndividual(*lBredIndividual, ioContext);
		} else if(mHOFFilter.mOn &&
		          ((mHOFFilter.mDemeWorst == NULL) || (mHOFFilter.mDemeWorst->isLess(*lBredIndividual) == false)) &&
		          ((mHOFFilter.mVivaWorst == NULL) || (mHOFFilter.mVivaWorst->isLess(*lBredIndividual) == false))) {
			// Not better than the worst entry of any hall-of-fame at the start of the
			// loop, which the replay only raises: it cannot enter (class description).
			if(mHOFFilter.mMarkers) {
				lParallelState->mDeferred.push_back(DeferredHallOfFameUpdate{this, Individual::Handle(), lParallelState->mOffspring});
			}
		} else {
			Individual::Handle lRecorded = lBredIndividual;
			if(inChild.getPointer() != lParallelState->mAlternativeChild) {
				const Allocator* lIndividualAlloc = ioContext.getSystem().getFactory().findAllocator(lBredIndividual->getType());
				Beagle_NonNullPointerAssertM(lIndividualAlloc);
				lRecorded = castObjectT<Individual*>(lIndividualAlloc->allocate());
				lRecorded->copy(*lBredIndividual, ioContext.getSystem());
			}
			lParallelState->mDeferred.push_back(DeferredHallOfFameUpdate{this, lRecorded, lParallelState->mOffspring});
		}
	}

	return lBredIndividual;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the breeding probability of the child breeder.
 *  \param inChild Node of this operator in the breeder tree; must not be NULL.
 *  \return The value of getBreedingProba() of the breeder in the first child of
 *    \p inChild: an evaluation operator adds no probability of its own.
 */
double EvaluationOp::getBreedingProba(const BreederNode::Handle& inChild)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(inChild);
	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	return inChild->getBreederOp()->getBreedingProba(inChild->getFirstChild());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates the individuals of the deme whose fitness is missing or invalid.
 *  \param ioDeme Deme to process.
 *  \param ioContext Evolutionary context; the individual handle and index are
 *    set to each evaluated individual, then restored.
 *
 *  Calls prepareStats(), evaluates each individual whose fitness is NULL or
 *  invalid (in parallel under OpenMP, see the class description), marks the new
 *  fitness valid and traces it in the History when the System has one; then
 *  adds the number of evaluations to the context counters (updateStats()) and
 *  updates the halls-of-fame with the deme (updateHallOfFameWithDeme()). When
 *  no individual needed an evaluation, a warning is logged at the basic level,
 *  suggesting Beagle::EC::InvalidateFitnessOp.
 */
void EvaluationOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Evaluating the fitness of the individuals in the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");

	Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
	unsigned int       lOldIndividualIndex = ioContext.getIndividualIndex();

	prepareStats(ioDeme, ioContext);
	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));

	int lNbrEvaluations = 0; // Used to count how many evaluations have been done.

	// The individuals to evaluate, in index order. Splitting this list rather
	// than the whole deme shares the evaluations, the only costly iterations,
	// evenly between the threads under OpenMP.
	std::vector<unsigned int> lToEvaluate;
	lToEvaluate.reserve(ioDeme.size());
	for(unsigned int i = 0; i < ioDeme.size(); ++i) {
		if((ioDeme[i]->getFitness() == NULL) || (ioDeme[i]->getFitness()->isValid() == false)) {
			lToEvaluate.push_back(i);
		}
	}
	const int lSize = lToEvaluate.size();

#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	// Nothing to evaluate: no context is cloned and no thread is started.
	if(lSize > 0) {
		OpenMP::Handle         lOpenMP = castHandleT<OpenMP>(ioContext.getSystem().getComponent("OpenMP"));
		const Factory&         lFactory = ioContext.getSystem().getFactory();
		const std::string&     lContextName = lFactory.getConceptTypeName("Context");
		Context::Alloc::Handle lContextAlloc = castHandleT<Context::Alloc>(lFactory.getAllocator(lContextName));
		Context::Bag           lContexts(lOpenMP->getMaxNumThreads());
		for(unsigned int i = 0; i < lOpenMP->getMaxNumThreads(); ++i) {
			lContexts[i] = castHandleT<Context>(lContextAlloc->clone(ioContext));
			lContexts[i]->setThreadIndex(i);
		}
		// An exception must not leave an OpenMP parallel region: each iteration catches
		// it, the loop runs to its end, and the exception of the lowest individual index
		// is rethrown after the loop (as in GP::Tree::getRootType), so that the error
		// reported does not depend on the thread schedule.
		std::exception_ptr lException;
		int                lExceptionIndex = lSize;
		// Evaluates the k-th individual of the list with the context of thread t;
		// returns 1 if it evaluated it.
		const auto lEvaluate = [&](int k, unsigned int t) -> int {
			int                lEvaluated = 0;
			const unsigned int i = lToEvaluate[k];
			try {
				// Checked again, as 4.0.0 did: an evaluation may give another individual
				// of the deme a valid fitness (group evaluation), which is then skipped.
				if((ioDeme[i]->getFitness() == NULL) || (ioDeme[i]->getFitness()->isValid() == false)) {
					Beagle_LogVerboseM(
						ioContext.getSystem().getLogger(),
						std::string("Evaluating the fitness of the ") + uint2ordinal(i + 1) +
							" individual");
					Context& lContext = *lContexts[t];
					lContext.setIndividualIndex(i);
					lContext.setIndividualHandle(ioDeme[i]);
					ioDeme[i]->setFitness(evaluate(*ioDeme[i], lContext));
					ioDeme[i]->getFitness()->setValid();
					if(lHistory != NULL) {
#pragma omp critical(Beagle_History)
						{
							lHistory->allocateID(*ioDeme[i]);
							lHistory->trace(lContext, std::vector<HistoryID>(), ioDeme[i], getName(), "evaluation");
						}
					}
					lEvaluated = 1;
					Beagle_LogVerboseM(ioContext.getSystem().getLogger(), *ioDeme[i]->getFitness());
				}
			} catch(...) {
#pragma omp critical(Beagle_EvaluationOp_Exception)
				{
					if(k < lExceptionIndex) {
						lException = std::current_exception();
						lExceptionIndex = k;
					}
				}
			}
			return lEvaluated;
		};
#if defined(BEAGLE_USE_OMP_R)
		// One contiguous block of the list per thread, run by a team of threads or
		// block after block in this thread (Beagle::ParallelLoop), with the team of
		// the 4.0.0 `parallel for` (omp_get_max_threads(), which init() set to
		// ec.omp.threads). Each thread counts its evaluations in a counter of its
		// own cache line (none is allocated for a team of one), summed after the loop.
		struct alignas(64) Count
		{
			int mValue = 0;
		};
		// At most one thread per prepared context (and randomizer): a program that
		// raised omp_set_num_threads() above ec.omp.threads after init() indexed
		// past them (4.1.0).
		const unsigned int lTeam = std::min(ParallelLoop::getImplicitTeamSize(), lOpenMP->getMaxNumThreads());
		int                lSingle = 0;
		std::vector<Count> lCounts((lTeam > 1) ? lTeam : 0);
		lOpenMP->runStatic(mEvaluationLoop, lSize, lTeam, [&](int k, unsigned int t) {
			const int lEvaluated = lEvaluate(k, t);
			if(lTeam > 1)
				lCounts[t].mValue += lEvaluated;
			else
				lSingle += lEvaluated;
		});
		lNbrEvaluations += lSingle;
		for(const Count& lCount : lCounts) lNbrEvaluations += lCount.mValue;
#else
		// At most one thread per prepared context (see Beagle::OpenMP::getMaxNumThreads()).
		const int lNumThreads = int(lContexts.size());
#pragma omp parallel for reduction(+ : lNbrEvaluations) schedule(dynamic) num_threads(lNumThreads)
		for(int k = 0; k < lSize; ++k) lNbrEvaluations += lEvaluate(k, ThreadIndex::current());
#endif
		if(lException) std::rethrow_exception(lException);
	}
#else
	for(int k = 0; k < lSize; ++k) {
		const unsigned int i = lToEvaluate[k];
		// Checked again, as 4.0.0 did: an evaluation may give another individual
		// of the deme a valid fitness (group evaluation), which is then skipped.
		if((ioDeme[i]->getFitness() == NULL) || (ioDeme[i]->getFitness()->isValid() == false)) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("Evaluating the fitness of the ") + uint2ordinal(i + 1) +
					" individual");
			ioContext.setIndividualIndex(i);
			ioContext.setIndividualHandle(ioDeme[i]);
			ioDeme[i]->setFitness(evaluate(*ioDeme[i], ioContext));
			ioDeme[i]->getFitness()->setValid();
			if(lHistory != NULL) {
				lHistory->allocateID(*ioDeme[i]);
				lHistory->trace(ioContext, std::vector<HistoryID>(), ioDeme[i], getName(), "evaluation");
			}
			++lNbrEvaluations;
			Beagle_LogVerboseM(ioContext.getSystem().getLogger(), *ioDeme[i]->getFitness());
		}
	}
#endif

	ioContext.setIndividualIndex(lOldIndividualIndex);
	ioContext.setIndividualHandle(lOldIndividualHandle);

	updateStats(lNbrEvaluations, ioContext);
	updateHallOfFameWithDeme(ioDeme, ioContext);

	// Warn if the operator has not evaluated anything
	if(lNbrEvaluations == 0) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			std::string("Warning!  The '") + getName() + "' operator did not evaluate any individuals.  " +
				"Consider using the 'InvalidateFitnessOp' operator to force evaluation of every individual.");
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Prepares the evaluation counters of the context for a generation.
 *  \param ioDeme Deme about to be evaluated.
 *  \param ioContext Evolutionary context whose counters are set.
 *
 *  The deme's statistics (the member `Stats`, allocated through the factory's
 *  `Stats` concept and added to the deme if missing) tell where the counts
 *  stand. Valid statistics are those computed at the end of the previous
 *  generation; invalid ones were already prepared in this generation, or
 *  were never computed. The cases, for the deme counters:
 *  | Deme statistics | Generation count | Total count |
 *  |---|---|---|
 *  | valid | 0 | its `total-processed` item, or 0 at generation 0 or without the item; the statistics are then marked invalid |
 *  | just allocated | 0 | 0 |
 *  | invalid, of the previous generation, or any invalid statistics at generation 0 | kept | kept (an earlier evaluation operator of this generation prepared them) |
 *  | invalid, of another generation (no statistics operator, or a restart from a milestone written within a generation) | 0 | kept |
 *  The same is done for the vivarium counters with the vivarium's statistics,
 *  only when the context's deme index is 0.
 */
void EvaluationOp::prepareStats(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	// Valid statistics are those of the previous generation: the first
	// evaluation operator of a generation starts a new count from them and
	// invalidates them. Statistics just allocated start from zero. Statistics
	// already invalid, and computed at the previous generation, were prepared
	// by an earlier evaluation operator of this generation: the counts are kept,
	// so that every evaluation of the generation is counted. Invalid statistics
	// older than that were not computed at the end of the previous generation
	// (no statistics operator, or a restart from a milestone written within a
	// generation): the count of the generation starts at zero and the total
	// goes on.
	const unsigned int lGeneration = ioContext.getGeneration();
	Stats::Handle      lDemeStats = ioDeme.getStats();
	bool               lNewDemeStats = false;

	if(lDemeStats == NULL) {
		const Factory&       lFactory = ioContext.getSystem().getFactory();
		Stats::Alloc::Handle lStatsAlloc =
			castHandleT<Stats::Alloc>(lFactory.getConceptAllocator("Stats"));
		lDemeStats = castHandleT<Stats>(lStatsAlloc->allocate());
		ioDeme.addMember(lDemeStats);
		lNewDemeStats = true;
	}

	if(lDemeStats->isValid()) {
		ioContext.setProcessedDeme(0);
		if((ioContext.getGeneration() != 0) && (ioDeme.getStats()->existItem("total-processed"))) {
			ioContext.setTotalProcessedDeme((unsigned int)ioDeme.getStats()->getItem("total-processed"));
		} else
			ioContext.setTotalProcessedDeme(0);
		ioDeme.getStats()->setInvalid();
	} else if(lNewDemeStats) {
		ioContext.setProcessedDeme(0);
		ioContext.setTotalProcessedDeme(0);
	} else if((lGeneration != 0) && ((lDemeStats->getGeneration() + 1) != lGeneration)) {
		ioContext.setProcessedDeme(0);
	}

	if(ioContext.getDemeIndex() == 0) {

		Stats::Handle lVivaStats = ioContext.getVivarium().getStats();
		bool          lNewVivaStats = false;

		if(lVivaStats == NULL) {
			const Factory&       lFactory = ioContext.getSystem().getFactory();
			Stats::Alloc::Handle lStatsAlloc =
				castHandleT<Stats::Alloc>(lFactory.getConceptAllocator("Stats"));
			lVivaStats = castHandleT<Stats>(lStatsAlloc->allocate());
			ioContext.getVivarium().addMember(lVivaStats);
			lNewVivaStats = true;
		}

		if(lVivaStats->isValid()) {
			ioContext.setProcessedVivarium(0);
			if((ioContext.getGeneration() != 0) && (lVivaStats->existItem("total-processed"))) {
				ioContext.setTotalProcessedVivarium((unsigned int)lVivaStats->getItem("total-processed"));
			} else
				ioContext.setTotalProcessedVivarium(0);
			lVivaStats->setInvalid();
		} else if(lNewVivaStats) {
			ioContext.setProcessedVivarium(0);
			ioContext.setTotalProcessedVivarium(0);
		} else if((lGeneration != 0) && ((lVivaStats->getGeneration() + 1) != lGeneration)) {
			ioContext.setProcessedVivarium(0);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the hall-of-fame sizes and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::BreederOp::registerParams(), then registers `ec.hof.vivasize`
 *  (UInt, default 1) and `ec.hof.demesize` (UInt, default 0), or takes the
 *  existing entries, shared by all evaluation operators of the System.
 */
void EvaluationOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	BreederOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Number of individuals kept in vivarium's hall-of-fame ";
		lOSS << "(best individuals so far). Note that a hall-of-fame contains only ";
		lOSS << "copies of the best individuals so far and is not used by the evolution ";
		lOSS << "process.";
		Register::Description lDescription(
			"Vivarium's hall-of-fame size",
			"UInt",
			"1",
			lOSS.str());
		mVivaHOFSize = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.hof.vivasize", new UInt(1), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Number of individuals kept in each deme's hall-of-fame ";
		lOSS << "(best individuals so far). Note that a hall-of-fame contains only ";
		lOSS << "copies of the best individuals so far and is not used by the evolution ";
		lOSS << "process.";
		Register::Description lDescription(
			"Demes' hall-of-fame size",
			"UInt",
			"0",
			lOSS.str());
		mDemeHOFSize = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.hof.demesize", new UInt(0), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates one individual outside of an evolution.
 *  \param inIndividual Individual to evaluate; its fitness is not changed.
 *  \param ioSystem System used to evaluate it.
 *  \return The fitness returned by evaluate().
 *
 *  Used by the evolver's test option, to evaluate an individual read from a
 *  file, for example on test data. A new context is allocated through the
 *  `Context` concept, with only its system and individual handles set: it has
 *  no deme, vivarium or generation, so an evaluate() that reads them cannot be
 *  used this way. The individual and its new fitness are logged at the info
 *  level. No counter, History or hall-of-fame is updated.
 */
Fitness::Handle EvaluationOp::test(Individual::Handle inIndividual, System::Handle ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle_LogInfoM(ioSystem->getLogger(), "Testing the following individual:" << (*inIndividual));

	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(ioSystem->getFactory().getConceptAllocator("Context"));
	Context::Handle lContext = castHandleT<Context>(lContextAlloc->allocate());
	lContext->setSystemHandle(ioSystem);
	lContext->setIndividualHandle(inIndividual);
	Fitness::Handle lFitness = evaluate(*inIndividual, *lContext);

	Beagle_LogInfoM(ioSystem->getLogger(), "New fitness of the individual: " << *lFitness);

	return lFitness;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Updates the deme's and the vivarium's halls-of-fame with a deme.
 *  \param ioDeme Deme whose individuals are offered to the halls-of-fame.
 *  \param ioContext Evolutionary context; gives the vivarium.
 *
 *  When `ec.hof.demesize` is greater than 0, the deme's hall-of-fame (allocated
 *  through the `HallOfFame` concept and added to the deme if missing) is
 *  updated with Beagle::HallOfFame::updateWithDeme(); the same is done for the
 *  vivarium's hall-of-fame when `ec.hof.vivasize` is greater than 0.
 */
void EvaluationOp::updateHallOfFameWithDeme(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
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
		Beagle_LogDetailedM(ioContext.getSystem().getLogger(), "Updating the vivarium's hall-of-fame");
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
 *  \brief Updates the halls-of-fame of the context's deme and of the vivarium
 *    with one individual.
 *  \param ioIndividual Individual offered to the halls-of-fame.
 *  \param ioContext Evolutionary context; gives the deme and the vivarium.
 *
 *  Same as updateHallOfFameWithDeme() for a single individual, with
 *  Beagle::HallOfFame::updateWithIndividual(); used by breed().
 */
void EvaluationOp::updateHallOfFameWithIndividual(Individual& ioIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mDemeHOFSize->getWrappedValue() > 0) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Updating the deme hall-of-fame");
		HallOfFame::Handle lHoF = ioContext.getDeme().getHallOfFame();
		if(lHoF == NULL) {
			const Factory&                  lFactory = ioContext.getSystem().getFactory();
			const HallOfFame::Alloc::Handle lHoFAlloc =
				castHandleT<HallOfFame::Alloc>(lFactory.getConceptAllocator("HallOfFame"));
			lHoF = castHandleT<HallOfFame>(lHoFAlloc->allocate());
			ioContext.getDeme().addMember(lHoF);
		}
		lHoF->updateWithIndividual(mDemeHOFSize->getWrappedValue(), ioIndividual, ioContext);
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
		lHoF->updateWithIndividual(mVivaHOFSize->getWrappedValue(), ioIndividual, ioContext);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a number of evaluations to the four counters of the context.
 *  \param inNumProcessed Number of individuals evaluated.
 *  \param ioContext Evolutionary context whose deme and vivarium counters, of
 *    the generation and in total, are incremented.
 */
void EvaluationOp::updateStats(unsigned int inNumProcessed, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	ioContext.setProcessedDeme(ioContext.getProcessedDeme() + inNumProcessed);
	ioContext.setTotalProcessedDeme(ioContext.getTotalProcessedDeme() + inNumProcessed);
	ioContext.setProcessedVivarium(ioContext.getProcessedVivarium() + inNumProcessed);
	ioContext.setTotalProcessedVivarium(ioContext.getTotalProcessedVivarium() + inNumProcessed);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether breed() can be called from several threads at once.
 *  \return True: breed() writes only its context, the individual it breeds and,
 *    once before a parallel breeding, the statistics (see
 *    Beagle::BreederOp::isBreedParallelSafe()). evaluate() must then be safe to
 *    call from several threads at once, as operate() already requires.
 */
bool EvaluationOp::isBreedParallelSafe() const
{
	return true;
}


/*!
 *  \brief Prepares the deme statistics and the hall-of-fame filter before a
 *    parallel breeding.
 *  \param inNumThreads Number of threads (unused here).
 *  \param ioContext Context of the replacement strategy; its deme handle must be set.
 *
 *  Calls prepareStats() when the deme statistics are missing or still valid, as
 *  the first breed() of the generation does, so that the threads find them
 *  prepared and do not write them. Then sets up the hall-of-fame filter of the
 *  loop (mHOFFilter; see "Hall-of-fame updates in a parallel breeding" in the
 *  class description). See Beagle::BreederOp::prepareParallelBreeding().
 */
void EvaluationOp::prepareParallelBreeding(unsigned int /*inNumThreads*/, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Deme& lDeme = *ioContext.getDemeHandle();
	if((lDeme.getStats() == NULL) || lDeme.getStats()->isValid()) {
		prepareStats(lDeme, ioContext);
	}

	mHOFFilter = HallOfFameFilter();
	if(isHallOfFameUpdateFilterable() == false) return;
	const unsigned int lDemeSize = mDemeHOFSize->getWrappedValue();
	const unsigned int lVivaSize = mVivaHOFSize->getWrappedValue();
	const Individual*  lDemeWorst = NULL;
	const Individual*  lVivaWorst = NULL;
	if((lDemeSize > 0) && (findFullHallOfFameWorst(static_cast<const Deme&>(lDeme).getHallOfFame(), lDemeSize, lDemeWorst) == false)) return;
	if((lVivaSize > 0) && (findFullHallOfFameWorst(ioContext.getVivarium().getHallOfFame(), lVivaSize, lVivaWorst) == false)) return;
	mHOFFilter.mOn = true;
	mHOFFilter.mDemeWorst = lDemeWorst;
	mHOFFilter.mVivaWorst = lVivaWorst;
	if((lDemeWorst == NULL) && (lVivaWorst == NULL)) return;  // no hall updated: nothing to replay
	mHOFFilter.mMarkers = (lDemeSize >= 2) || (lVivaSize >= 2) || ioContext.getSystem().getLogger().isLogged(Logger::eVerbose);
	const Individual* lProbe = lDemeWorst;
	if((lProbe == NULL) || ((lVivaWorst != NULL) && lVivaWorst->isLess(*lProbe))) lProbe = lVivaWorst;
	mHOFFilter.mRejectionProbe = const_cast<Individual*>(lProbe);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Clears the hall-of-fame filter at the end of a parallel breeding.
 *  \param ioContext Context of the replacement strategy (unused here).
 *
 *  Releases the rejection probe and the pointers to the entries of the
 *  halls-of-fame. See Beagle::BreederOp::finishParallelBreeding().
 */
void EvaluationOp::finishParallelBreeding(Context& /*ioContext*/)
{
	mHOFFilter = HallOfFameFilter();
}


/*!
 *  \brief Tells whether a parallel breeding may leave out the hall-of-fame
 *    updates of offspring that cannot enter.
 *  \return True here.
 *
 *  The filter (see "Hall-of-fame updates in a parallel breeding" in the class
 *  description) assumes the acceptance rule of
 *  updateHallOfFameWithIndividual() and Beagle::HallOfFame::updateWithIndividual():
 *  an individual enters a full hall only if the worst entry isLess() than it. A
 *  subclass that overrides updateHallOfFameWithIndividual() with another rule
 *  must override this method to return false.
 */
bool EvaluationOp::isHallOfFameUpdateFilterable() const
{
	return true;
}
