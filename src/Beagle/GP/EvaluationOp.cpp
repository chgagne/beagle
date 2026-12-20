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
 *  \file   Beagle/GP/EvaluationOp.cpp
 *  \brief  Source code of class GP::EvaluationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <string>
#include <vector>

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
 *  This is the method Beagle::EvaluationOp calls, in the evaluation loop and in
 *  breed(). For the time of the call, the context holds the primitive table that
 *  speeds up setValue() (see Beagle::GP::Context, Primitive table of an
 *  evaluation); it is emptied when the GP evaluate() returns or throws.
 */
Fitness::Handle GP::EvaluationOp::evaluate(Beagle::Individual& inIndividual,
                                           Beagle::Context&    ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Context& lContext = castObjectT<GP::Context&>(ioContext);
	const bool   lStarted = lContext.beginPrimitiveTable();
	try {
		Fitness::Handle lFitness = evaluate(castObjectT<GP::Individual&>(inIndividual), lContext);
		if(lStarted) lContext.endPrimitiveTable();
		return lFitness;
	} catch(...) {
		if(lStarted) lContext.endPrimitiveTable();
		throw;
	}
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
 *  \brief Prepares a parallel breeding: deme statistics and per-thread values.
 *  \param inNumThreads Number of threads that will call breed().
 *  \param ioContext Context of the replacement strategy.
 *
 *  Calls Beagle::EvaluationOp::prepareParallelBreeding(), then
 *  Beagle::GP::PrimitiveSuperSet::setNumberOfThreads() (when the system has a
 *  primitive super set) and setNumberOfThreads() with \p inNumThreads, as
 *  operate() does before its parallel loop: a run restarted from a milestone
 *  breeds before any operate().
 */
void GP::EvaluationOp::prepareParallelBreeding(unsigned int inNumThreads, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle::EvaluationOp::prepareParallelBreeding(inNumThreads, ioContext);
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().haveComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet != NULL) lSuperSet->setNumberOfThreads(inNumThreads);
	setNumberOfThreads(inNumThreads);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the value of the primitives of a given name, in every primitive set.
 *  \param inName Name of the primitives (for example `X`).
 *  \param inValue New value, passed to Beagle::GP::Primitive::setInputValue(); its
 *    type must be the one the primitive holds.
 *  \param ioContext Context of the evaluation; its system gives the primitive
 *    super set, and its thread index (Beagle::Context::getThreadIndex()) the
 *    thread whose value a Beagle::GP::TokenT receives.
 *  \throw Beagle::RunTimeException If the system has no primitive super set
 *    (thrown by Beagle::System::getComponent()), or no primitive set holds a
 *    primitive named \p inName.
 *
 *  Each primitive set that holds a primitive of that name has it set, so a
 *  variable shared by the main tree and the ADF trees is set once. The value is
 *  set on the instance of the primitive set, which the tree nodes share (see
 *  Beagle::GP::Tree); with Beagle::GP::TokenT, the usual input terminal, it is
 *  the value of the context's thread that changes, so evaluate() can call this
 *  method from several threads at once (see Beagle::GP::TokenT::setInputValue()
 *  for a context not bound to a thread). A primitive whose setValue() is not
 *  implemented throws Beagle::InternalException.
 *
 *  During evaluate(), the primitives of each name are looked up once per
 *  individual and then taken from the context's primitive table (see
 *  Beagle::GP::Context, Primitive table of an evaluation); outside it, and for a
 *  name no set holds, the lookup is done at each call. Since 4.1.0, an
 *  evaluate() must therefore not replace the primitive sets of the super set
 *  after it has called this method: the table would still give the primitives
 *  of the replaced sets. Sets replaced between evaluations (a milestone
 *  restart, for example) are found again.
 */
void GP::EvaluationOp::setValue(const std::string& inName,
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
		Primitive::Handle lPrimitive = (*lSuperSet)[i]->getPrimitiveByName(inName);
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
