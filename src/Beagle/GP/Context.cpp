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
 *  \file   Beagle/GP/Context.cpp
 *  \brief  Implementation of the class GP::Context.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */


#include "Beagle/GP.hpp"

#include <atomic>

using namespace Beagle;


/*!
 *  \brief Constructs a GP context with an empty call stack and no execution limit
 *    (allowed time 0, allowed nodes UINT_MAX).
 */
GP::Context::Context() :
	mAllowedExecutionTime(0.0),
	mNodesExecutionCount(0),
	mAllowedNodesExecution(UINT_MAX)
{ }


/*!
 *  \brief Throws if the execution timer is past the allowed execution time.
 *  \throw Beagle::GP::MaxTimeExecutionException If the time elapsed since the
 *    timer's last reset is greater than the allowed time.
 *
 *  The out-of-line part of checkExecutionTime(), called only when a time limit
 *  is set, so that the inline test stays small in the interpreter.
 */
void GP::Context::checkExecutionTimeLimit() const
{
	Beagle_StackTraceBeginM();
	const double lTimeElapsed = mExecutionTimer.getValue();
	if(lTimeElapsed > mAllowedExecutionTime) {
		throw GP::MaxTimeExecutionException(
			std::string("Elapsed for the individual execution is more than allowed time"),
			lTimeElapsed,
			mAllowedExecutionTime);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Throws the exception for a run that executed too many nodes.
 *  \throw Beagle::GP::MaxNodesExecutionException Always, with the current count
 *    and the allowed number of nodes.
 *
 *  The out-of-line part of incrementNodesExecuted(), called once the count goes
 *  over the limit, so that the inline test stays small in the interpreter.
 */
void GP::Context::throwMaxNodesExecution() const
{
	Beagle_StackTraceBeginM();
	throw Beagle::GP::MaxNodesExecutionException(
		std::string("Number of GP nodes executed exceeded maximum allowed"),
		mNodesExecutionCount,
		mAllowedNodesExecution);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the next epoch of a primitive table (see checkInputSlot()).
 *  \param inEpoch Current epoch of the table.
 *  \return In a Debug build, a value no table of the process had before (a
 *    process-wide atomic counter), so that a slot bound by a context that was
 *    destroyed is not taken for one of a new context at the same address (the
 *    per-thread clones of each parallel evaluation). In other builds,
 *    \p inEpoch + 1, which no check reads.
 */
unsigned long GP::Context::nextInputEpoch(unsigned long inEpoch)
{
#ifndef BEAGLE_NDEBUG
	(void)inEpoch;
	static std::atomic<unsigned long> sEpoch(0);
	return sEpoch.fetch_add(1, std::memory_order_relaxed) + 1;
#else  // BEAGLE_NDEBUG
	return inEpoch + 1;
#endif // BEAGLE_NDEBUG
}


/*!
 *  \brief Starts the primitive table of an evaluation (see the class description).
 *  \return True if this call started the table, and the caller must end it with
 *    endPrimitiveTable(); false if a table is already in progress (a nested
 *    evaluation, which then uses it) or if the context has no system.
 */
bool GP::Context::beginPrimitiveTable()
{
	Beagle_StackTraceBeginM();
	if((mPrimitiveTable.mSystem != NULL) || (mSystemHandle == NULL)) return false;
	mPrimitiveTable.mSystem = mSystemHandle.getPointer();
	mPrimitiveTable.mEpoch = nextInputEpoch(mPrimitiveTable.mEpoch);
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Ends the primitive table of an evaluation: empties it and makes it inactive.
 */
void GP::Context::endPrimitiveTable()
{
	Beagle_StackTraceBeginM();
	mPrimitiveTable.mSystem = NULL;
	mPrimitiveTable.mPrimitives.clear();
	mPrimitiveTable.mEpoch = nextInputEpoch(mPrimitiveTable.mEpoch);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the primitives named \p inName in every primitive set, from the
 *    table of the evaluation in progress.
 *  \param inName Name of the primitives, as given to setValue().
 *  \return The primitives of that name, in the order of the primitive sets of the
 *    super set; NULL if no table is in progress for the context's current system,
 *    if the system has no primitive super set, or if no set has a primitive of
 *    that name (the caller then takes its usual path, which throws).
 *
 *  A name not yet in the table is looked up as setValue() did in 4.0.0
 *  (Beagle::GP::PrimitiveSet::getPrimitiveByName() in each set, aliases
 *  included) and the result is stored.
 */
const std::vector<GP::Primitive*>* GP::Context::findPrimitives(const std::string& inName)
{
	Beagle_StackTraceBeginM();
	if((mPrimitiveTable.mSystem == NULL) || (mPrimitiveTable.mSystem != mSystemHandle.getPointer())) return NULL;
	std::unordered_map<std::string, std::vector<GP::Primitive*>>::const_iterator lIter =
		mPrimitiveTable.mPrimitives.find(inName);
	if(lIter != mPrimitiveTable.mPrimitives.end()) return &lIter->second;
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(mSystemHandle->haveComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet == NULL) return NULL;
	std::vector<GP::Primitive*> lPrimitives;
	for(unsigned int i = 0; i < lSuperSet->size(); ++i) {
		GP::Primitive::Handle lPrimitive = (*lSuperSet)[i]->getPrimitiveByName(inName);
		if(lPrimitive != NULL) lPrimitives.push_back(lPrimitive.getPointer());
	}
	if(lPrimitives.empty()) return NULL;
	return &mPrimitiveTable.mPrimitives.emplace(inName, std::move(lPrimitives)).first->second;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Resolves an input variable for the evaluation in progress.
 *  \param inName Name of the primitives (for example `X`).
 *  \return A slot holding the primitives of that name in every primitive set, in
 *    the order of the sets (see Beagle::GP::InputSlot for its validity).
 *  \throw Beagle::RunTimeException If the system has no primitive super set, or
 *    if no primitive set holds a primitive named \p inName (the message of
 *    Beagle::GP::EvaluationOp::setValue() by name).
 *
 *  During an evaluation, the slot points to the entry of the context's primitive
 *  table, filled now if the name was not set yet. Outside an evaluation, the
 *  primitives are looked up in each set and copied into the slot. Usually
 *  called through Beagle::GP::EvaluationOp::bindInput().
 */
GP::InputSlot GP::Context::bindInput(const std::string& inName)
{
	Beagle_StackTraceBeginM();
	GP::InputSlot lSlot;
	lSlot.mContext = this;
	lSlot.mEpoch = mPrimitiveTable.mEpoch;
	const std::vector<GP::Primitive*>* lPrimitives = findPrimitives(inName);
	if(lPrimitives != NULL) {
		lSlot.mTable = lPrimitives;
		return lSlot;
	}
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(getSystem().getComponent("GP-PrimitiveSuperSet"));
	for(unsigned int i = 0; i < lSuperSet->size(); i++) {
		GP::Primitive::Handle lPrimitive = (*lSuperSet)[i]->getPrimitiveByName(inName);
		if(lPrimitive != NULL) lSlot.mOwned.push_back(lPrimitive.getPointer());
	}
	if(lSlot.mOwned.empty()) {
		std::string lMessage = "The primitive named '";
		lMessage += inName;
		lMessage += "' was not found in any ";
		lMessage += "of the primitive sets. Maybe the primitive was not properly inserted ";
		lMessage += "or the name is mispelled.";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	return lSlot;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that an input slot may be used with this context now.
 *  \param inSlot Slot to check.
 *  \throw Beagle::RunTimeException If the slot was never bound, was bound by
 *    another context, or was bound before the start or the end of an evaluation
 *    of this context (see Beagle::GP::InputSlot, Validity).
 *
 *  Called by Beagle::GP::EvaluationOp::setValue(const InputSlot&, const Object&,
 *  GP::Context&) and its Coev counterpart in Debug builds only.
 */
void GP::Context::checkInputSlot(const GP::InputSlot& inSlot) const
{
	Beagle_StackTraceBeginM();
	if(inSlot.mContext == NULL)
		throw Beagle_RunTimeExceptionM("GP::InputSlot used without being bound: get it from bindInput().");
	if(inSlot.mContext != this)
		throw Beagle_RunTimeExceptionM(
			"GP::InputSlot used with another context than the one that bound it: bind the inputs with "
			"the context of the evaluation.");
	if(inSlot.mEpoch != mPrimitiveTable.mEpoch)
		throw Beagle_RunTimeExceptionM(
			"GP::InputSlot used after the evaluation in which it was bound: bind the inputs again at "
			"each evaluation (GP::EvaluationOp::bindInput() in evaluate()).");
	Beagle_StackTraceEndM();
}
