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
