/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/EvaluationOp.cpp
 *  \brief  Source code of class GP::EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a GP evaluation operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
GP::EvaluationOp::EvaluationOp(std::string inName) :
	Beagle::EvaluationOp(inName)
{ }


/*!
 *  \brief Casts the individual and the context to their GP types and calls the GP
 *    evaluate().
 *  \param inIndividual Individual to evaluate; it must be a Beagle::GP::Individual.
 *  \param ioContext Evolutionary context; it must be a Beagle::GP::Context.
 *  \return The fitness returned by evaluate(GP::Individual&, GP::Context&).
 *
 *  This is the method Beagle::EvaluationOp calls.
 */
Fitness::Handle GP::EvaluationOp::evaluate(Beagle::Individual& inIndividual,
                                           Beagle::Context&    ioContext)
{
	Beagle_StackTraceBeginM();
	return evaluate(castObjectT<GP::Individual&>(inIndividual), castObjectT<GP::Context&>(ioContext));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates the invalid individuals of the deme, after giving the primitives and
 *    this operator one slot per thread.
 *  \param ioDeme Deme to process.
 *  \param ioContext Context of the evolution.
 *
 *  The number of threads is Beagle::OpenMP::getMaxNumThreads() (parameter
 *  `ec.omp.threads`), `omp_get_max_threads()` if the system has no OpenMP
 *  component, at least 1, or 1 without OpenMP. It is passed to
 *  Beagle::GP::PrimitiveSuperSet::setNumberOfThreads() (when the system has a
 *  primitive super set) and to setNumberOfThreads(); then
 *  Beagle::EvaluationOp::operate() evaluates the deme. This is the only place
 *  where per-thread state is resized, outside of any parallel region.
 */
void GP::EvaluationOp::operate(Deme& ioDeme, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	unsigned int lNumThreads = 1;
#ifdef BEAGLE_HAVE_OPENMP
	OpenMP::Handle lOpenMP = castHandleT<OpenMP>(ioContext.getSystem().haveComponent("OpenMP"));
	lNumThreads = (lOpenMP != NULL) ? lOpenMP->getMaxNumThreads() : omp_get_max_threads();
	if(lNumThreads == 0) lNumThreads = 1;
#endif // BEAGLE_HAVE_OPENMP
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().haveComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet != NULL) lSuperSet->setNumberOfThreads(lNumThreads);
	setNumberOfThreads(lNumThreads);
	Beagle::EvaluationOp::operate(ioDeme, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the number of threads that will evaluate individuals.
 *  \param inCount Number of threads of the coming parallel evaluations.
 *
 *  Called by operate() before each evaluation of a deme, outside parallel regions.
 *  Evaluation operators with state written during evaluation keep it in a
 *  Beagle::PerThreadT and override this method to resize it. The default does nothing.
 */
void GP::EvaluationOp::setNumberOfThreads(unsigned int /*inCount*/)
{ }


/*!
 *  \brief Sets the value of the primitives of a given name, in every primitive set.
 *  \param inName Name of the primitives (for example `X`).
 *  \param inValue New value, passed to Beagle::GP::Primitive::setValue(); its type
 *    must be the one the primitive holds.
 *  \param ioContext Context of the evaluation; its system gives the primitive
 *    super set.
 *  \throw Beagle::RunTimeException If the system has no primitive super set, or
 *    no primitive set holds a primitive named \p inName.
 *
 *  Each primitive set that holds a primitive of that name has it set, so a
 *  variable shared by the main tree and the ADF trees is set once. The value is
 *  set on the instance of the primitive set, which the tree nodes share (see
 *  Beagle::GP::Tree); with Beagle::GP::TokenT, the usual input terminal, it is
 *  the calling thread's value that changes, so evaluate() can call this method
 *  from several threads at once. A primitive whose setValue() is not
 *  implemented throws Beagle::InternalException.
 */
void GP::EvaluationOp::setValue(std::string   inName,
                                const Object& inValue,
                                GP::Context&  ioContext) const
{
	Beagle_StackTraceBeginM();
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet == NULL) {
		throw Beagle_RunTimeExceptionM("There should be a GP::PrimitiveSuperSet component in the system");
	}
	bool lValueFound = false;
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Setting the primitives named '") + inName +
			std::string("' to the value: ") + inValue.serialize());
	for(unsigned int i = 0; i < lSuperSet->size(); i++) {
		Primitive::Handle lPrimitive = (*lSuperSet)[i]->getPrimitiveByName(inName);
		if(!lPrimitive) continue;
		lValueFound = true;
		lPrimitive->setValue(inValue);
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
