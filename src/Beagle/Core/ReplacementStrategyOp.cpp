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
 *  \file   Beagle/Core/ReplacementStrategyOp.cpp
 *  \brief  Implementation of class ReplacementStrategyOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <utility>
#include <vector>

using namespace Beagle;


#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
namespace
{

// Calls inFunction on the operator of every node of the trees rooted at
// inRoot and its siblings, depth first.
template <class Function>
void forEachBreederOp(const BreederNode* inRoot, Function inFunction)
{
	std::vector<const BreederNode*> lStack(1, inRoot);
	while(lStack.empty() == false) {
		const BreederNode* lNode = lStack.back();
		lStack.pop_back();
		for(; lNode != NULL; lNode = lNode->getNextSibling().getPointer()) {
			inFunction(*lNode->getBreederOp());
			if(lNode->getFirstChild() != NULL) lStack.push_back(lNode->getFirstChild().getPointer());
		}
	}
}

// Whether every operator of the trees rooted at inNode and its siblings
// answers true to isBreedParallelSafe().
bool isTreeParallelSafe(const BreederNode* inNode)
{
	for(const BreederNode* lNode = inNode; lNode != NULL; lNode = lNode->getNextSibling().getPointer()) {
		if((lNode->getBreederOp() == NULL) || (lNode->getBreederOp()->isBreedParallelSafe() == false)) return false;
		if(isTreeParallelSafe(lNode->getFirstChild().getPointer()) == false) return false;
	}
	return true;
}

} // namespace
#endif


/*!
 *  \brief Constructs a replacement strategy with no breeder tree.
 *  \param inName Name of the operator, used as its XML tag.
 */
ReplacementStrategyOp::ReplacementStrategyOp(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Builds the roulette wheel that picks the alternative breeding each offspring.
 *  \param outRoulette Roulette filled; its values are the indices of the
 *    alternatives (0 for the root node, 1 for its next sibling, and so on).
 *  \param ioContext Evolutionary context; its logger is used.
 *  \throw Beagle::RunTimeException If no breeder tree is set (an empty element
 *    of the operator in the configuration), checked in every build.
 *
 *  Inserts each alternative (see the class description) with the weight
 *  Beagle::BreederOp::getBreedingProba() of its operator. If the weights do not sum
 *  to 1 within \f$10^{-4}\f$, a message is logged at the Info level, and the wheel
 *  is used as is: selection is proportional to the weights, whatever their sum
 *  (Beagle::RouletteT). The wheel is then reordered by decreasing weight
 *  (Beagle::RouletteT::optimize()). Subclasses call it at each operate(), so that
 *  probabilities changed during the run apply at once.
 */
void ReplacementStrategyOp::buildRoulette(RouletteT<unsigned int>& outRoulette,
                                          Context&                 ioContext) const
{
	Beagle_StackTraceBeginM();
	if(getRootNode() == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("Replacement strategy '") + getName() +
		                               "' has no breeder tree: give it at least one breeder operator in the configuration.");
	}

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Building routing tables of the replacement strategy");

	outRoulette.clear();
	unsigned int i = 0;
	for(BreederNode::Handle lChild = getRootNode(); lChild != NULL; lChild = lChild->getNextSibling()) {
		outRoulette.insert(i++, lChild->getBreederOp()->getBreedingProba(lChild->getFirstChild()));
	}

	if(std::fabs(1.0 - outRoulette.back().first) > 0.0001) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			std::string("Sum of probabilities of breeder operators children to ") +
				std::string("replacement strategy named '") + getName() +
				std::string("' is different from 1.0 (value: ") + dbl2str(outRoulette.back().first) +
				std::string(")"));
	}

	outRoulette.optimize();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of every operator of the breeder trees.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Walks every tree, depth first (Beagle::BreederNode::registerParams()); does
 *  nothing if no tree is set. This class registers no parameter of its own.
 */
void ReplacementStrategyOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if(mBreederRoot != NULL) mBreederRoot->registerParams(ioSystem);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes every operator of the breeder trees.
 *  \param ioSystem Evolutionary system.
 *
 *  Walks every tree, depth first (Beagle::BreederNode::init()); does nothing if no
 *  tree is set.
 */
void ReplacementStrategyOp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if(mBreederRoot != NULL) mBreederRoot->init(ioSystem);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the breeder trees from the operator's XML element.
 *  \param inIter XML node of the element, named after the operator.
 *  \param ioSystem Evolutionary system; its factory creates the operators.
 *  \throw Beagle::IOException If the element does not have the operator's name, if
 *    a child element names an operator unknown to the factory, or one that is not
 *    a Beagle::BreederOp.
 *
 *  The trees held are dropped. Each child element becomes one alternative,
 *  appended to the sibling chain of the root in file order, and its content is
 *  read by Beagle::BreederNode::readWithSystem(), which builds the subtree. The
 *  operators get the name the factory resolves for the element's name, so that
 *  an alias reads as the type's name. See the class description for the format.
 */
void ReplacementStrategyOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	setRootNode(NULL);
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			// The node allocates and checks its operator as it reads the element.
			BreederNode::Handle lNode = new BreederNode;
			lNode->readWithSystem(lChild, ioSystem);
			if(getRootNode() == NULL) {
				setRootNode(lNode);
			} else {
				BreederNode::Handle lBreederChild;
				for(lBreederChild = getRootNode(); lBreederChild->getNextSibling() != NULL;
				    lBreederChild = lBreederChild->getNextSibling());
				lBreederChild->setNextSibling(lNode);
			}
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's element with its breeder trees.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes an element named after the operator holding each alternative's tree, in
 *  order, in the format read by readWithSystem().
 */
void ReplacementStrategyOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag(getName(), inIndent);
	for(BreederNode::Handle lNode = getRootNode(); lNode != NULL; lNode = lNode->getNextSibling()) {
		lNode->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether breedOffspring() breeds in parallel.
 *  \param inCount Number of offspring to breed.
 *  \param ioContext Evolutionary context of the strategy.
 *  \return True in an OpenMP build when all of these hold: at least two offspring
 *    and two threads (Beagle::OpenMP::getMaxNumThreads()), the caller is not
 *    already in a parallel region or a parallel breeding, `ec.omp.breed` is true
 *    (Beagle::OpenMP::isBreedParallel()), the System has no History component
 *    (its IDs and traces would follow the thread schedule), and every operator of
 *    the breeder trees answers true to Beagle::BreederOp::isBreedParallelSafe().
 *    Always false without OpenMP.
 */
bool ReplacementStrategyOp::canBreedInParallel([[maybe_unused]] unsigned int inCount, [[maybe_unused]] Context& ioContext) const
{
	Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	if(inCount < 2) return false;
	OpenMP::Handle lOpenMP = castHandleT<OpenMP>(ioContext.getSystem().haveComponent("OpenMP"));
	if(lOpenMP == NULL) return false;
	if(lOpenMP->getMaxNumThreads() < 2) return false;
	if(lOpenMP->inParallelSection() || BreederOp::isBreedingInParallel()) return false;
	if(lOpenMP->isBreedParallel() == false) return false;
	if(ioContext.getSystem().haveComponent("History") != NULL) return false;
	return isTreeParallelSafe(getRootNode().getPointer());
#else
	return false;
#endif
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Breeds offspring with the breeder trees and appends them to a bag.
 *  \param ioPool Breeding pool given to the breed() calls, usually the deme; it
 *    is not modified.
 *  \param inCount Number of offspring to breed.
 *  \param inRoulette Roulette of the alternatives, from buildRoulette().
 *  \param ioOffspring Bag to which the offspring are appended, in order; it may
 *    be the deme itself when the pool is another bag.
 *  \param ioContext Evolutionary context; its deme handle must be set.
 *  \throw Beagle::AssertException (Debug builds) If an alternative or its
 *    operator is NULL or a breed() returns NULL. Any exception of a breed() call
 *    is passed on; in parallel, the one of the lowest offspring index.
 *
 *  For each offspring, draws an alternative from \p inRoulette, calls its
 *  operator's breed() with the alternative's first child and \p ioPool, and
 *  appends the result.
 *
 *  **Serial loop.** When canBreedInParallel() is false (always without OpenMP),
 *  the offspring are bred one after the other with \p ioContext and the
 *  randomizer of the calling thread, each appended as soon as it is bred: this is
 *  the loop the strategies of 4.0.0 had, with the same draws and results. A
 *  Beagle::BreederOp::SerialBreedScope gives the loop one History lookup and
 *  reusable scratch contexts, and lends it the spare individuals of the deme
 *  (see "Recycled individuals" in the class description).
 *
 *  **Parallel loop.** Otherwise:
 *  - before the loop, Beagle::BreederOp::prepareParallelBreeding() is called on
 *    every operator of the trees (depth first, from the root and its siblings),
 *    so that no thread writes the state an operator sets up at its first
 *    breed(): the deme statistics for Beagle::EvaluationOp, as the first
 *    evaluation of the generation would, and the per-thread values of the GP
 *    primitives for Beagle::GP::EvaluationOp;
 *  - each thread gets a context cloned from \p ioContext (`Context` concept) and
 *    breeds a block of offspring (static blocks in STATIC mode, so that the
 *    offspring of each thread, and so its randomizer's draws, depend only on the
 *    thread count; dynamic in DYNAMIC mode) into a slot of its own, with its
 *    share of the spare individuals of the deme (see "Recycled individuals" in
 *    the class description); in STATIC mode, Beagle::ParallelLoop runs the
 *    blocks in a team of threads or one after the other in the calling thread
 *    (`ec.omp.serial`), with the same results;
 *  - the evaluation operators do not update the halls-of-fame in the loop: each
 *    update is recorded with its offspring index, and they are applied after the
 *    loop, in offspring order (and in call order within an offspring), with
 *    \p ioContext, which is the sequence of updates of a serial loop (an
 *    offspring that the hall-of-fame filter of Beagle::EvaluationOp found
 *    unable to enter is not recorded, or is replayed as a marker with the
 *    operator's rejection probe: the updates have the same effect);
 *  - after the loop and these updates, Beagle::BreederOp::finishParallelBreeding()
 *    is called on every operator of the trees, also when an exception is passed on;
 *  - the evaluations counted in each thread's context are added to the four
 *    counters of \p ioContext, and its individual handle and index are set to
 *    those the last offspring left in its thread's context;
 *  - an exception does not leave the loop: the breeding of that offspring stops,
 *    the others go on, and the exception of the lowest offspring index is thrown
 *    after the loop, before the halls-of-fame are updated and the offspring
 *    appended.
 */
void ReplacementStrategyOp::breedOffspring(Individual::Bag&               ioPool,
                                           unsigned int                   inCount,
                                           const RouletteT<unsigned int>& inRoulette,
                                           Individual::Bag&               ioOffspring,
                                           Context&                       ioContext) const
{
	Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	if(canBreedInParallel(inCount, ioContext)) {
		OpenMP::Handle lOpenMP = castHandleT<OpenMP>(ioContext.getSystem().getComponent("OpenMP"));
		const int      lNumThreads = lOpenMP->getMaxNumThreads();

		// finishParallelBreeding() runs on every operator whatever happens after
		// the first prepareParallelBreeding() (a throwing prepare or context
		// clone included), so that no operator keeps the state of the loop.
		const auto lFinish = [&]() {
			forEachBreederOp(getRootNode().getPointer(), [&](BreederOp& ioOp) { ioOp.finishParallelBreeding(ioContext); });
		};
		Context::Bag lContexts(lNumThreads);
		try {
			// Shared state that the operators would write at their first breed().
			forEachBreederOp(getRootNode().getPointer(), [&](BreederOp& ioOp) {
				ioOp.prepareParallelBreeding((unsigned int)lNumThreads, ioContext);
			});
			const Factory&         lFactory = ioContext.getSystem().getFactory();
			Context::Alloc::Handle lContextAlloc = castHandleT<Context::Alloc>(lFactory.getConceptAllocator("Context"));
			for(int t = 0; t < lNumThreads; ++t) {
				lContexts[t] = castHandleT<Context>(lContextAlloc->clone(ioContext));
				lContexts[t]->setThreadIndex((unsigned int)t);
			}
		} catch(...) {
			lFinish();
			throw;
		}
		std::vector<BreederOp::BreedState> lStates(lNumThreads);
		// The spares of the deme, one contiguous share per thread (moved, so no
		// reference count is written), merged back after the loop.
		Deme::SpareIndividuals&      lSpares = ioContext.getDeme().mSpares;
		std::vector<Individual::Bag> lThreadSpares(lNumThreads);
		const std::size_t            lNumSpares = lSpares.mIndividuals.size();
		for(int t = 0; t < lNumThreads; ++t) {
			const std::size_t lBegin = (lNumSpares * std::size_t(t)) / std::size_t(lNumThreads);
			const std::size_t lEnd = (lNumSpares * std::size_t(t + 1)) / std::size_t(lNumThreads);
			for(std::size_t k = lBegin; k < lEnd; ++k) lThreadSpares[t].push_back(std::move(lSpares.mIndividuals[k]));
		}
		lSpares.mIndividuals.clear();
		for(int t = 0; t < lNumThreads; ++t) {
			lStates[t].mParallel = true;
			lStates[t].mSystem = &ioContext.getSystem();
			lStates[t].mSpares = &lThreadSpares[t];
		}
		// A serial loop of the calling thread (a SerialBreedScope) gets its state back after the loop.
		BreederOp::BreedState* const lCallerState = BreederOp::getBreedState();

		Individual::Bag    lBred(inCount);
		std::exception_ptr lException;
		int                lExceptionIndex = int(inCount);
		int                lLastThread = 0;
		const int          lCount = int(inCount);
		// Breeds offspring i with the context, state and randomizer of thread t.
		const auto lBreed = [&](int i, unsigned int t) {
			BreederOp::BreedState& lState = lStates[t];
			Context&               lContext = *lContexts[t];
			try {
				lState.mOffspring = (unsigned int)i;
				lState.mScratchDepth = 0;
				// Plain pointers: the nodes are shared by all threads, and copying
				// their handles would write their reference counts.
				unsigned int       lIndexBreeder = inRoulette.select(ioContext.getSystem().getRandomizer());
				const BreederNode* lSelectedBreeder = getRootNode().getPointer();
				for(unsigned int j = 0; j < lIndexBreeder; ++j)
					lSelectedBreeder = lSelectedBreeder->getNextSibling().getPointer();
				Beagle_NonNullPointerAssertM(lSelectedBreeder);
				Beagle_NonNullPointerAssertM(lSelectedBreeder->getBreederOp());
				lState.mAlternativeChild = lSelectedBreeder->getFirstChild().getPointer();
				Individual::Handle lBredIndiv =
					lSelectedBreeder->getBreederOp()->breed(ioPool, lSelectedBreeder->getFirstChild(), lContext);
				Beagle_NonNullPointerAssertM(lBredIndiv);
				lBred[i] = lBredIndiv;
				if(i == (lCount - 1)) lLastThread = int(t);
			} catch(...) {
#pragma omp critical(Beagle_ReplacementStrategyOp_Exception)
				{
					if(i < lExceptionIndex) {
						lException = std::current_exception();
						lExceptionIndex = i;
					}
				}
			}
		};
#if defined(BEAGLE_USE_OMP_R)
		// One contiguous block of offspring per thread, bred by a team of threads
		// or block after block in this thread (Beagle::ParallelLoop); each block
		// runs with its thread's breeding state.
		lOpenMP->runStatic(
			mBreedingLoop, lCount, (unsigned int)lNumThreads,
			[&](unsigned int t) { BreederOp::setBreedState(&lStates[t]); },
			lBreed,
			[](unsigned int) { BreederOp::setBreedState(NULL); });
#else
#pragma omp parallel num_threads(lNumThreads)
		{
			const unsigned int lThread = ThreadIndex::current();
			BreederOp::setBreedState(&lStates[lThread]);
#pragma omp for schedule(dynamic)
			for(int i = 0; i < lCount; ++i) lBreed(i, lThread);
			BreederOp::setBreedState(NULL);
		}
#endif
		BreederOp::setBreedState(lCallerState);
		lSpares.mDemand = 0;
		for(int t = 0; t < lNumThreads; ++t) {
			for(std::size_t k = 0; k < lThreadSpares[t].size(); ++k) lSpares.mIndividuals.push_back(std::move(lThreadSpares[t][k]));
			lSpares.mDemand += lStates[t].mSpareDemand;
		}
		lThreadSpares.clear();
		lSpares.trim();
		if(lException) {
			lFinish();
			std::rethrow_exception(lException);
		}

		// Evaluation counters: each thread's context started from those of ioContext.
		const unsigned int lProcessedDeme = ioContext.getProcessedDeme();
		const unsigned int lTotalProcessedDeme = ioContext.getTotalProcessedDeme();
		const unsigned int lProcessedViva = ioContext.getProcessedVivarium();
		const unsigned int lTotalProcessedViva = ioContext.getTotalProcessedVivarium();
		for(int t = 0; t < lNumThreads; ++t) {
			const Context& lContext = *lContexts[t];
			ioContext.setProcessedDeme(ioContext.getProcessedDeme() + (lContext.getProcessedDeme() - lProcessedDeme));
			ioContext.setTotalProcessedDeme(ioContext.getTotalProcessedDeme() + (lContext.getTotalProcessedDeme() - lTotalProcessedDeme));
			ioContext.setProcessedVivarium(ioContext.getProcessedVivarium() + (lContext.getProcessedVivarium() - lProcessedViva));
			ioContext.setTotalProcessedVivarium(ioContext.getTotalProcessedVivarium() + (lContext.getTotalProcessedVivarium() - lTotalProcessedViva));
		}
		ioContext.setIndividualHandle(lContexts[lLastThread]->getIndividualHandle());
		ioContext.setIndividualIndex(lContexts[lLastThread]->getIndividualIndex());

		// Hall-of-fame updates, in offspring order.
		std::vector<BreederOp::DeferredHallOfFameUpdate> lDeferred;
		for(int t = 0; t < lNumThreads; ++t) {
			lDeferred.insert(lDeferred.end(), lStates[t].mDeferred.begin(), lStates[t].mDeferred.end());
		}
		std::stable_sort(lDeferred.begin(), lDeferred.end(),
		                 [](const BreederOp::DeferredHallOfFameUpdate& inLeft, const BreederOp::DeferredHallOfFameUpdate& inRight) {
							 return inLeft.mOffspring < inRight.mOffspring;
						 });
		// A marker (no individual) stands for an offspring that could not enter:
		// offering the operator's rejection probe makes the same rejected update.
		try {
			for(BreederOp::DeferredHallOfFameUpdate& lUpdate : lDeferred) {
				Individual& lIndividual = (lUpdate.mIndividual != NULL) ? *lUpdate.mIndividual : *lUpdate.mOperator->mHOFFilter.mRejectionProbe;
				lUpdate.mOperator->updateHallOfFameWithIndividual(lIndividual, ioContext);
			}
		} catch(...) {
			lFinish();
			throw;
		}
		lFinish();

		ioOffspring.insert(ioOffspring.end(), lBred.begin(), lBred.end());
		return;
	}
#endif

	BreederOp::SerialBreedScope lScope(ioContext.getSystem(), &ioContext.getDeme());
	for(unsigned int i = 0; i < inCount; ++i) {
		lScope.nextOffspring();
		unsigned int       lIndexBreeder = inRoulette.select(ioContext.getSystem().getRandomizer());
		const BreederNode* lSelectedBreeder = getRootNode().getPointer();
		for(unsigned int j = 0; j < lIndexBreeder; ++j)
			lSelectedBreeder = lSelectedBreeder->getNextSibling().getPointer();
		Beagle_NonNullPointerAssertM(lSelectedBreeder);
		Beagle_NonNullPointerAssertM(lSelectedBreeder->getBreederOp());
		Individual::Handle lBredIndiv =
			lSelectedBreeder->getBreederOp()->breed(ioPool, lSelectedBreeder->getFirstChild(), ioContext);
		Beagle_NonNullPointerAssertM(lBredIndiv);
		ioOffspring.push_back(lBredIndiv);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Keeps replaced individuals as spares of a deme, for its next breeding
 *    loop, and empties the bag.
 *  \param ioReplaced Individuals no longer in the deme; emptied. Those that
 *    are held elsewhere (by the deme, a hall-of-fame, a migration buffer, a
 *    context, the History...), that are not recyclable
 *    (Beagle::Individual::isRecyclable()) or that exceed the number of spares
 *    the deme's last breeding loop asked for are freed, as without recycling.
 *  \param ioDeme Deme the individuals were replaced in.
 *
 *  See "Recycled individuals" in the class description. Spares that the last
 *  loop did not use count towards the limit, and the ones above it are freed
 *  first. Call it after the replacement, outside of any breeding loop of the
 *  deme.
 */
void ReplacementStrategyOp::recycle(Individual::Bag& ioReplaced, Deme& ioDeme) const
{
	Beagle_StackTraceBeginM();
	Deme::SpareIndividuals& lSpares = ioDeme.mSpares;
	const std::size_t       lLimit = lSpares.mDemand;
	if(lSpares.mIndividuals.size() > lLimit) lSpares.mIndividuals.resize(lLimit);
	for(std::size_t i = 0; (i < ioReplaced.size()) && (lSpares.mIndividuals.size() < lLimit); ++i) {
		Individual::Handle& lIndividual = ioReplaced[i];
		if((lIndividual != NULL) && (lIndividual->getRefCounter() == 1) && lIndividual->isRecyclable()) {
			lSpares.mIndividuals.push_back(std::move(lIndividual));
		}
	}
	ioReplaced.clear();
	Beagle_StackTraceEndM();
}
