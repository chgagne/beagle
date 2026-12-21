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
 *  \file   Beagle/Coev/GPEvaluationOp.cpp
 *  \brief  Source code of class Coev::GPEvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Coev.hpp"

#include <string>
#include <vector>

using namespace Beagle;


/*!
 *  \brief Constructs a co-evolutionary GP evaluation operator.
 *  \param inName Name of the operator.
 */
Coev::GPEvaluationOp::GPEvaluationOp(std::string inName) :
	Beagle::Coev::EvaluationOp(inName)
{ }


/*!
 *  \brief Evaluates the pending sets of the exchange with a primitive table in
 *    each GP context.
 *  \param ioSets Pending sets of the exchange, sorted by EvalSet::mID.
 *
 *  Starts the primitive table (see Beagle::GP::Context, Primitive table of an
 *  evaluation) of each set's context that is a Beagle::GP::Context with a
 *  System, calls Coev::EvaluationOp::evaluatePendingSets (which calls
 *  evaluateSets()), and ends the tables it started, also when evaluateSets()
 *  throws (the exception is then rethrown). The copies of a context that
 *  Coev::EvaluationOp::evaluateSetParallel makes for its threads start their
 *  own tables.
 */
void Coev::GPEvaluationOp::evaluatePendingSets(EvalSetVector& ioSets)
{
	Beagle_StackTraceBeginM();
	std::vector<GP::Context*> lStarted;
	for(std::size_t i = 0; i < ioSets.size(); ++i) {
		GP::Context* lContext = dynamic_cast<GP::Context*>(ioSets[i].mContext.getPointer());
		if((lContext != NULL) && lContext->beginPrimitiveTable()) lStarted.push_back(lContext);
	}
	try {
		Beagle::Coev::EvaluationOp::evaluatePendingSets(ioSets);
	} catch(...) {
		for(std::size_t i = 0; i < lStarted.size(); ++i) lStarted[i]->endPrimitiveTable();
		throw;
	}
	for(std::size_t i = 0; i < lStarted.size(); ++i) lStarted[i]->endPrimitiveTable();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the value of the primitives with a given name, in every primitive set.
 *  \param inName Name of the primitives to set, such as a variable "X".
 *  \param inValue Value given to each of them with
 *    Beagle::GP::Primitive::setInputValue().
 *  \param ioContext GP context whose System holds the primitive super set
 *    (component "GP-PrimitiveSuperSet").
 *  \throw Beagle::RunTimeException If the System has no component
 *    "GP-PrimitiveSuperSet" (thrown by Beagle::System::getComponent), or if no
 *    primitive set holds a primitive named \p inName.
 *
 *  Looks the name up in each primitive set of the super set and sets every
 *  primitive found. A primitive that does not override
 *  Beagle::GP::Primitive::setValue throws Beagle::InternalException. For a
 *  Beagle::GP::TokenT, a context bound to a thread (the per-thread contexts of
 *  Beagle::Coev::EvaluationOp) sets that thread's value; an unbound context sets
 *  every thread's value outside an OpenMP parallel region, the calling
 *  thread's inside one.
 *
 *  During a round of evaluation (evaluatePendingSets()), the primitives of each
 *  name are looked up once per round and context and then taken from the
 *  context's primitive table (see Beagle::GP::Context, Primitive table of an
 *  evaluation); otherwise, and for a name no set holds, the lookup is done at
 *  each call. Since 4.1.0, evaluateSets() must therefore not replace the
 *  primitive sets of a super set after it has called this method in a round.
 */
void Coev::GPEvaluationOp::setValue(const std::string& inName,
                                    const Object&      inValue,
                                    GP::Context&       ioContext) const
{
	Beagle_StackTraceBeginM();
	const std::vector<GP::Primitive*>* lPrimitives = ioContext.findPrimitives(inName);
	if(lPrimitives != NULL) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Setting the primitives named '") + inName +
				std::string("' to the value: ") + inValue.serialize());
		for(std::size_t i = 0; i < lPrimitives->size(); ++i) (*lPrimitives)[i]->setInputValue(inValue, ioContext);
		return;
	}
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
	bool lValueFound = false;
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Setting the primitives named '") + inName +
			std::string("' to the value: ") + inValue.serialize());
	for(unsigned int i = 0; i < lSuperSet->size(); i++) {
		GP::Primitive::Handle lPrimitive = (*lSuperSet)[i]->getPrimitiveByName(inName);
		if(!lPrimitive) continue;
		lValueFound = true;
		lPrimitive->setInputValue(inValue, ioContext);
	}
	if(lValueFound == false) {
		std::string lMessage = "The primitive named '";
		lMessage += inName;
		lMessage += "' was not found in any ";
		lMessage += "of the primitive sets. Maybe the primitive was not properly inserted ";
		lMessage += "or the name is mispelled.";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	Beagle_StackTraceEndM();
}
