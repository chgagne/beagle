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
 *  \file   Beagle/Core/BreederOp.cpp
 *  \brief  Source code of class BreederOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a breeder operator.
 *  \param inName Name of the operator, normally its type name in the factory.
 */
BreederOp::BreederOp(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Writes the operator as an element named after it, with the content written
 *    by writeContent().
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 */
void BreederOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes and content of the operator's element, without the
 *    element itself; writes nothing here.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Subclasses override it to write their attributes, such as the register keys
 *  they use (`repropb="ec.repro.prob"` for a selection operator). It is called by
 *  write() and by Beagle::BreederNode::write().
 */
void BreederOp::writeContent(Beagle::XML::Streamer&, bool) const
{ }


namespace
{
// Breeding state of the calling thread (see "Breeding state" in the class
// description of Beagle::BreederOp), NULL outside of a breeding loop.
thread_local void* gBreedState = NULL;

// History component of a System, NULL if it has none. The System owns it.
History* findHistory(System& ioSystem)
{
	Component::Handle lComponent = ioSystem.haveComponent("History");
	return castObjectT<History*>(lComponent.getPointer());
}
} // namespace


/*!
 *  \brief Tells whether breed() can be called from several threads at once.
 *  \return False here: a replacement strategy whose breeder tree holds this
 *    operator breeds its offspring serially.
 *
 *  See "Threading: parallel breeding" in the class description for what a safe
 *  operator must guarantee. The selection, crossover, mutation, evaluation and
 *  fitness invalidation operators of the library return true.
 */
bool BreederOp::isBreedParallelSafe() const
{
	return false;
}


/*!
 *  \brief Prepares the operator for a parallel breeding; does nothing here.
 *  \param inNumThreads Number of threads that will call breed().
 *  \param ioContext Context of the replacement strategy (its deme handle is set).
 *
 *  Called by Beagle::ReplacementStrategyOp::breedOffspring() on every operator of
 *  its breeder trees, in the calling thread, before it breeds in parallel (not
 *  before a serial loop). An operator whose breed() would otherwise write shared
 *  state on its first call, or that keeps per-thread state, prepares it here.
 */
void BreederOp::prepareParallelBreeding(unsigned int /*inNumThreads*/, Context& /*ioContext*/)
{ }


/*!
 *  \brief Ends a parallel breeding prepared by prepareParallelBreeding(); does
 *    nothing here.
 *  \param ioContext Context of the replacement strategy.
 *
 *  Called by Beagle::ReplacementStrategyOp::breedOffspring() on every operator of
 *  its breeder trees, in the calling thread, after its parallel loop and the
 *  hall-of-fame updates deferred by the loop, also when the loop or the updates
 *  threw. An operator releases here the state it set up in
 *  prepareParallelBreeding() for the loop (Beagle::EvaluationOp clears its
 *  hall-of-fame filter). It must not throw.
 */
void BreederOp::finishParallelBreeding(Context& /*ioContext*/)
{ }


/*!
 *  \brief Tells whether the calling thread is breeding an offspring in the parallel
 *    loop of Beagle::ReplacementStrategyOp::breedOffspring().
 *  \return True inside that loop (false in a serial loop). The System then has
 *    no History component (the loop is serial when it has one).
 */
bool BreederOp::isBreedingInParallel()
{
	const BreedState* lState = static_cast<const BreedState*>(gBreedState);
	return (lState != NULL) && lState->mParallel;
}


/*!
 *  \brief Returns the breeding state of the calling thread, in a parallel or a
 *    serial loop.
 *  \return The state, NULL outside of a breeding loop.
 */
BreederOp::BreedState* BreederOp::getBreedState()
{
	return static_cast<BreedState*>(gBreedState);
}


/*!
 *  \brief Returns the parallel breeding state of the calling thread.
 *  \return The state set by Beagle::ReplacementStrategyOp::breedOffspring() for
 *    its parallel loop, or NULL outside of it (in a serial loop too).
 */
BreederOp::BreedState* BreederOp::getParallelBreedState()
{
	BreedState* lState = static_cast<BreedState*>(gBreedState);
	return ((lState != NULL) && lState->mParallel) ? lState : NULL;
}


/*!
 *  \brief Sets the breeding state of the calling thread.
 *  \param inState State of the thread for the loop, or NULL when the loop ends.
 */
void BreederOp::setBreedState(BreedState* inState)
{
	gBreedState = inState;
}


/*!
 *  \brief Returns the History component of a System, looked up once per breeding loop.
 *  \param ioSystem System of the caller.
 *  \return The History component, NULL if the System has none. In a breeding
 *    loop of \p ioSystem, the component resolved when the loop started (always
 *    NULL in a parallel loop); otherwise, the result of a lookup.
 */
History* BreederOp::getBreedHistory(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	const BreedState* lState = getBreedState();
	if((lState != NULL) && (lState->mSystem == &ioSystem)) return lState->mHistory;
	return findHistory(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lends a copy of a context, during a breeding loop.
 *  \param inOriginal Context copied.
 *  \return NULL outside of a breeding loop. Inside, a context of the type of
 *    the `Context` concept, equal to \p inOriginal (assigned with the concept's
 *    allocator), that the caller uses until it calls releaseScratchContext().
 *
 *  Gives the same result as cloning \p inOriginal with the `Context` allocator,
 *  without an allocation per call: the thread keeps the contexts it lent, and
 *  reuses them for the next offspring. Calls may nest (a crossover in the breeder
 *  tree of another crossover); each one gets its own context, and must be paired
 *  with a call to releaseScratchContext() in reverse order. The count is reset at
 *  each offspring, so that an exception thrown between the two calls does not
 *  leave a context lent. A lent context keeps the handles it was given until it
 *  is lent again or the loop ends; a caller that wants an individual released
 *  earlier sets the context's handles to NULL.
 */
Context* BreederOp::acquireScratchContext(const Context& inOriginal)
{
	Beagle_StackTraceBeginM();
	BreedState* lState = getBreedState();
	if(lState == NULL) return NULL;
	if(lState->mContextAlloc == NULL) {
		lState->mContextAlloc = inOriginal.getSystem().getFactory().getConceptAllocator("Context");
	}
	const Allocator& lAlloc = castObjectT<const Allocator&>(*lState->mContextAlloc);
	if(lState->mScratchDepth == lState->mScratchContexts.size()) {
		lState->mScratchContexts.push_back(Pointer(lAlloc.clone(inOriginal)));
	} else {
		lAlloc.copy(*lState->mScratchContexts[lState->mScratchDepth], inOriginal);
	}
	return castObjectT<Context*>(lState->mScratchContexts[lState->mScratchDepth++].getPointer());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the context lent last by acquireScratchContext().
 *
 *  Does nothing outside of a breeding loop.
 */
void BreederOp::releaseScratchContext()
{
	BreedState* lState = getBreedState();
	if((lState != NULL) && (lState->mScratchDepth > 0)) --lState->mScratchDepth;
}


/*!
 *  \brief Gives the calling thread a serial breeding state, unless it already has one.
 *  \param ioSystem System of the loop; its History component is looked up here,
 *    once for the loop.
 */
BreederOp::SerialBreedScope::SerialBreedScope(System& ioSystem) :
	mInstalled(false)
{
	Beagle_StackTraceBeginM();
	if(getBreedState() != NULL) return;
	mState.mParallel = false;
	mState.mSystem = &ioSystem;
	mState.mHistory = findHistory(ioSystem);
	setBreedState(&mState);
	mInstalled = true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes the state installed by the constructor, if it installed one.
 */
BreederOp::SerialBreedScope::~SerialBreedScope()
{
	if(mInstalled) setBreedState(NULL);
}


/*!
 *  \brief Starts the next offspring of the loop: no scratch context is lent any more.
 *
 *  Does nothing when the scope did not install its state.
 */
void BreederOp::SerialBreedScope::nextOffspring()
{
	mState.mScratchDepth = 0;
}
