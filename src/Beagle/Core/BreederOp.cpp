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
// State of the parallel breeding of the calling thread (see
// Beagle::ReplacementStrategyOp::breedOffspring()), NULL outside of it.
thread_local void* gParallelBreedState = NULL;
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
 *  \brief Tells whether the calling thread is breeding an offspring in the parallel
 *    loop of Beagle::ReplacementStrategyOp::breedOffspring().
 *  \return True inside that loop. The System then has no History component
 *    (the loop is serial when it has one), so that breed() can skip looking for it.
 */
bool BreederOp::isBreedingInParallel()
{
	return gParallelBreedState != NULL;
}


/*!
 *  \brief Returns the parallel breeding state of the calling thread.
 *  \return The state set by Beagle::ReplacementStrategyOp::breedOffspring() for
 *    its parallel loop, or NULL outside of it.
 */
BreederOp::ParallelBreedState* BreederOp::getParallelBreedState()
{
	return static_cast<ParallelBreedState*>(gParallelBreedState);
}


/*!
 *  \brief Sets the parallel breeding state of the calling thread.
 *  \param inState State of the thread for the parallel loop, or NULL when the
 *    loop ends.
 */
void BreederOp::setParallelBreedState(ParallelBreedState* inState)
{
	gParallelBreedState = inState;
}


/*!
 *  \brief Lends a copy of a context, during a parallel breeding.
 *  \param inOriginal Context copied.
 *  \return NULL outside of a parallel breeding. Inside, a context of the type of
 *    the `Context` concept, equal to \p inOriginal (assigned with the concept's
 *    allocator), that the caller uses until it calls releaseScratchContext().
 *
 *  Gives the same result as cloning \p inOriginal with the `Context` allocator,
 *  without an allocation per call: the thread keeps the contexts it lent, and
 *  reuses them for the next offspring. Calls may nest (a crossover in the breeder
 *  tree of another crossover); each one gets its own context, and must be paired
 *  with a call to releaseScratchContext() in reverse order. The count is reset at
 *  each offspring, so that an exception thrown between the two calls does not
 *  leave a context lent.
 */
Context* BreederOp::acquireScratchContext(const Context& inOriginal)
{
	Beagle_StackTraceBeginM();
	ParallelBreedState* lState = getParallelBreedState();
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
 *  Does nothing outside of a parallel breeding.
 */
void BreederOp::releaseScratchContext()
{
	ParallelBreedState* lState = getParallelBreedState();
	if((lState != NULL) && (lState->mScratchDepth > 0)) --lState->mScratchDepth;
}
